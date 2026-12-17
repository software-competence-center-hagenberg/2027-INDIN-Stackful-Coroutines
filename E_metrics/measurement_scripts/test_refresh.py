"""Refresh orchestration and tool-failure regressions using temporary data."""
import contextlib
import copy
import io
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import refresh
import metrics
import clang_tidy_cognitive


class RefreshTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.output = Path(self.temporary.name) / 'bundle'
        self.real_run = subprocess.run
        self.fail_project = None
        self.drop_case = False
        self.commands = []

    def fake_run(self, command, **kwargs):
        command = [str(arg) for arg in command]
        self.commands.append(command)
        if command[0] == 'git':
            return subprocess.CompletedProcess(command, 0, stdout='test-revision\n')
        if command[0] == sys.executable and command[1].endswith('compare_variants.py'):
            return self.real_run(command, **kwargs)
        if 'run_metrics.ps1' in command[command.index('-File') + 1] if '-File' in command else False:
            project = Path(command[command.index('-Root') + 1]).name
            if project == self.fail_project:
                return subprocess.CompletedProcess(command, 7)
            destination = Path(command[command.index('-CsvDir') + 1])
            for name in ('stepchain_metrics.csv', 'coroutine_metrics.csv', 'cognitive_summary.csv', 'cognitive_functions.csv'):
                shutil.copyfile(refresh.APPENDIX / 'E_metrics/raw_metrics' / project / name, destination / name)
            if project == 'IG-Q':
                # Emulate fresh outputs that differ from the retained data,
                # including a macro-ignored change with unchanged counted scores.
                path = destination / 'coroutine_metrics.csv'
                rows = refresh.read_csv(path)
                row = next(row for row in rows if 'case01_' in row['file'])
                row['scc_code'] = str(int(row['scc_code']) + 7)
                if self.drop_case:
                    rows.remove(row)
                refresh.write_csv(path, rows)
                path = destination / 'cognitive_summary.csv'
                rows = refresh.read_csv(path)
                row = next(row for row in rows if row['case'] == '1')
                row['clangtidy_coro_total_nomacro'] = str(int(row['clangtidy_coro_total_nomacro']) + 5)
                delta = int(row['clangtidy_coro_total_nomacro']) - int(row['clangtidy_step_total_nomacro'])
                row['clangtidy_delta_nomacro'] = str(delta)
                row['clangtidy_delta_pct_nomacro'] = f"{100 * delta / int(row['clangtidy_step_total_nomacro']):.1f}"
                refresh.write_csv(path, rows)
        if kwargs.get('stdout') is not None:
            kwargs['stdout'].write('test tool output\n')
        return subprocess.CompletedProcess(command, 0)

    def run_refresh(self, hashes=None):
        with patch.object(refresh.subprocess, 'run', side_effect=self.fake_run), \
             patch.object(refresh, 'find_scc', return_value='mock-scc'), \
             patch.object(refresh.shutil, 'which', return_value='mock-tool'), \
             patch.object(refresh, 'input_hashes', side_effect=hashes or [{'source': 'same'}, {'source': 'same'}]), \
             contextlib.redirect_stdout(io.StringIO()):
            return refresh.refresh(self.output, 'mock-powershell')

    def test_fresh_measurements_feed_merge_macro_report_and_all_figure_commands(self):
        retained = refresh.APPENDIX / 'E_metrics/raw_metrics/comparison_all.csv'
        original = retained.read_bytes()
        self.run_refresh()
        manifest = json.loads((self.output / 'manifest.json').read_text())
        self.assertEqual(manifest['status'], 'complete')
        merged = refresh.read_csv(self.output / 'E_metrics/raw_metrics/comparison_all.csv')
        self.assertEqual(len(merged), 75)
        old = next(row for row in refresh.read_csv(retained) if row['repo'] == 'IG-Q' and row['case'] == '1')
        new = next(row for row in merged if row['repo'] == 'IG-Q' and row['case'] == '1')
        self.assertEqual(int(new['coro_scc_code']), int(old['coro_scc_code']) + 7)
        self.assertEqual(int(new['cog_clangtidy_coro_total_nomacro']), int(old['cog_clangtidy_coro_total_nomacro']) + 5)
        macro = refresh.read_csv(self.output / 'E_metrics/raw_metrics/IG-Q/cognitive_macro_comparison.csv')[0]
        self.assertEqual(macro['coro_macros_ignored'], new['cog_clangtidy_coro_total_nomacro'])
        self.assertEqual(retained.read_bytes(), original)
        self.assertEqual(len([command for command in self.commands if any(arg.endswith('run_metrics.ps1') for arg in command)]), 3)
        for script in ('plot_comparison.py', 'plot_wait_order_heatmap.py', 'plot_ordered_waits_improvement.ps1', 'plot_waits_vs_cognitive_change.py', 'analyze_ordered_waits.ps1'):
            self.assertTrue(any(any(arg.endswith(script) for arg in command) for command in self.commands), script)

    def test_measurement_failure_stops_before_merge(self):
        self.fail_project = 'DG-Q'
        with self.assertRaisesRegex(RuntimeError, 'DG-Q-measure failed'):
            self.run_refresh()
        self.assertFalse((self.output / 'E_metrics/raw_metrics/comparison_all.csv').exists())
        self.assertEqual(json.loads((self.output / 'manifest.json').read_text())['status'], 'failed')

    def test_incomplete_measurement_is_rejected(self):
        self.drop_case = True
        with self.assertRaisesRegex(ValueError, 'Incomplete measurements'):
            self.run_refresh()
        self.assertFalse((self.output / 'E_metrics/raw_metrics/comparison_all.csv').exists())

    def test_changed_inputs_are_rejected(self):
        with self.assertRaisesRegex(RuntimeError, 'inputs changed'):
            self.run_refresh([{'source': 'before'}, {'source': 'after'}])
        self.assertFalse((self.output / 'E_metrics/raw_metrics/comparison_all.csv').exists())

    def test_existing_output_directory_is_not_overwritten(self):
        self.output.mkdir()
        sentinel = self.output / 'keep.txt'
        sentinel.write_text('keep')
        with self.assertRaises(FileExistsError):
            self.run_refresh()
        self.assertEqual(sentinel.read_text(), 'keep')

    def test_invalid_deltas_and_duplicate_cases_are_rejected(self):
        rows = refresh.read_csv(refresh.APPENDIX / 'E_metrics/raw_metrics/IG-Q/comparison.csv')
        bad = copy.deepcopy(rows)
        bad[0]['delta_lizard_cyclo'] = '999'
        with self.assertRaisesRegex(ValueError, 'Invalid measurement'):
            refresh.validate_comparison(bad, 'IG-Q')
        with self.assertRaisesRegex(ValueError, 'duplicate'):
            refresh.validate_comparison(rows + [rows[0]], 'IG-Q')


class ToolFailureTests(unittest.TestCase):
    def test_external_failures_cannot_become_zero_scores(self):
        failure = subprocess.CompletedProcess([], 1, stdout='', stderr='analysis failed')
        with patch.object(subprocess, 'run', return_value=failure):
            with self.assertRaises(RuntimeError):
                metrics.run_scc('scc', ['file.c'])
            with self.assertRaises(RuntimeError):
                metrics.run_lizard(sys.executable, ['file.c'])
            with self.assertRaises(RuntimeError):
                clang_tidy_cognitive.run_clang_tidy('tidy', 'file.c')
        self.assertEqual(metrics.find_lizard(), sys.executable)

    def test_compiler_diagnostic_is_rejected_even_with_zero_exit(self):
        failure = subprocess.CompletedProcess([], 0, stdout='', stderr='fatal error: missing.h')
        with patch.object(subprocess, 'run', return_value=failure):
            with self.assertRaises(RuntimeError):
                clang_tidy_cognitive.run_clang_tidy('tidy', 'file.c')


if __name__ == '__main__':
    unittest.main()
