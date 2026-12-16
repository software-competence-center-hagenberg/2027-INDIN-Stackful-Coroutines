"""Regression checks for clang-tidy report labels; no analysis tools required.

Run: python E_metrics/measurement_scripts/test_cognitive_report.py
The original project scripts are also checked when present beside the appendix.
"""
import contextlib
import importlib.util
import io
from pathlib import Path
import re
import subprocess
import sys
import unittest
from unittest.mock import patch

APPENDIX = Path(__file__).resolve().parents[2]
MISLABEL = re.compile(r"lizard cyclomatic total|per-function cognitive \+ lizard|"
                      r"(?:step|coro)_lizard_cyclo\s*=\s*sum", re.IGNORECASE)


def cognitive_scripts():
    paths = [APPENDIX / 'E_metrics/scoring_algorithm/clang_tidy_cognitive.py']
    paths.extend(sorted((APPENDIX / 'C_implementations').glob('*/scripts/clang_tidy_cognitive.py')))
    for project in ('initial_iterative', 'reproduction_v3', 'reproduction'):
        path = APPENDIX.parent / 'codesamples' / project / 'scripts/cognitive_complexity.py'
        if path.is_file():
            paths.append(path)
    return paths


class CognitiveReportTests(unittest.TestCase):
    def test_function_scores_are_reported_as_clang_tidy_cognitive(self):
        for path in cognitive_scripts():
            with self.subTest(script=str(path)):
                spec = importlib.util.spec_from_file_location('cognitive_report_under_test', path)
                module = importlib.util.module_from_spec(spec)
                spec.loader.exec_module(module)

                def scores(_tool, source, *_options):
                    return [('step_a', 3), ('step_b', 5)] if source == 'step.c' else [('coro', 2)]

                output = io.StringIO()
                with patch.object(sys, 'argv', [str(path), '--clang-tidy', 'mock', '--csv', 'mock-output']), \
                     patch.object(module, 'discover_cases', return_value=[(1, 'example', 'step.c', 'coro.c')]), \
                     patch.object(module, 'run_clang_tidy', side_effect=scores), \
                     patch.object(module, 'write_csv') as writer, \
                     patch.object(module.subprocess, 'run', return_value=subprocess.CompletedProcess([], 0, stdout='mock clang-tidy')), \
                     contextlib.redirect_stdout(output):
                    module.main()
                report = output.getvalue()
                self.assertIn('Step-Chain clang-tidy cognitive total: 8', report)
                self.assertIn('Coroutine clang-tidy cognitive total: 2', report)
                self.assertNotIn('lizard', report.lower())
                row = writer.call_args[0][0][0]
                self.assertEqual((row['step_total'], row['coro_total'], row['delta']), (8, 2, -6))
                self.assertFalse(any('lizard' in key for key in row))

    def test_scripts_and_saved_reports_have_no_misleading_labels(self):
        paths = cognitive_scripts()
        paths.extend((APPENDIX / 'C_implementations').glob('*/stepchain_complexity.txt'))
        for project in ('initial_iterative', 'reproduction_v3', 'reproduction'):
            path = APPENDIX.parent / 'codesamples' / project / 'stepchain_complexity.txt'
            if path.is_file():
                paths.append(path)
        for path in paths:
            with self.subTest(file=str(path)):
                self.assertIsNone(MISLABEL.search(path.read_text(encoding='utf-8-sig')))


if __name__ == '__main__':
    unittest.main()
