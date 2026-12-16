"""Reproduce metrics using the existing measurement and comparison scripts.

Run from any directory with Python 3.10+:
    python E_metrics/measurement_scripts/refresh.py --output-dir _metrics_refresh

The output must not already exist. It receives a standalone appendix-shaped
bundle with fresh raw metrics, wait summaries, figures, logs and provenance.
Retained results are not overwritten. Requires PowerShell, scc, clang-tidy,
and lizard, NumPy and Matplotlib installed for this Python interpreter.
"""
import argparse
import csv
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys

APPENDIX = Path(__file__).resolve().parents[2]
SCRIPTS = Path(__file__).resolve().parent
PROJECTS = ('IG-Q', 'DG-Q', 'DG-G')
sys.path.insert(0, str(SCRIPTS))
sys.path.insert(0, str(APPENDIX / 'E_metrics/scoring_algorithm'))
from compare_variants import METRICS
from metrics import find_scc


def read_csv(path):
    with Path(path).open(encoding='utf-8-sig', newline='') as stream:
        return list(csv.DictReader(stream))


def write_csv(path, rows):
    with Path(path).open('w', encoding='utf-8', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def validate_comparison(rows, project):
    """Require every case, both variants and all numerical measurements."""
    seen = set()
    pairs = [(f'step_{metric}', f'coro_{metric}', f'delta_{metric}') for metric in METRICS]
    pairs += [('cog_clangtidy_step_total', 'cog_clangtidy_coro_total', 'cog_delta_total'),
              ('cog_clangtidy_step_total_nomacro', 'cog_clangtidy_coro_total_nomacro', 'cog_clangtidy_delta_nomacro')]
    for row in rows:
        case = int(row['case'])
        if row['repo'] != project or case in seen or not 1 <= case <= 25:
            raise ValueError(f'Unexpected or duplicate comparison row: {project} case {case}')
        seen.add(case)
        if any(row[key] != '1' for key in ('step_present', 'coro_present', 'cognitive_present')):
            raise ValueError(f'Incomplete measurements: {project} case {case}')
        for step, coro, delta in pairs:
            sv, cv, dv = (int(row[key]) for key in (step, coro, delta))
            if sv < 0 or cv < 0 or cv - sv != dv:
                raise ValueError(f'Invalid measurement/difference: {project} case {case}, {delta}')
    if seen != set(range(1, 26)):
        raise ValueError(f'Missing comparison cases for {project}: {sorted(set(range(1, 26)) - seen)}')
    return sorted(rows, key=lambda row: int(row['case']))


def macro_comparison(rows):
    return [dict(case=row['case'], name=row['name'],
                 step_score=row['cog_clangtidy_step_total'],
                 coro_with_macros=row['cog_clangtidy_coro_total'],
                 delta_with_macros=row['cog_delta_total'],
                 coro_macros_ignored=row['cog_clangtidy_coro_total_nomacro'],
                 delta_macros_ignored=row['cog_clangtidy_delta_nomacro']) for row in rows]


def input_hashes():
    paths = list((APPENDIX / 'E_metrics/scoring_algorithm').glob('*.py'))
    paths += [SCRIPTS / name for name in ('refresh.py', 'run_metrics.ps1', 'compare_variants.py')]
    paths += [APPENDIX / 'B_setup/benchmark_specifications/mapping.csv',
              APPENDIX / 'E_metrics/ordered_waits/ordered_waits_by_implementation.csv']
    for project in PROJECTS:
        implementation = APPENDIX / 'C_implementations' / project
        paths += list((implementation / 'examples').glob('*.c'))
        paths += list((implementation / 'examples').glob('*.h'))
        paths += list((implementation / 'common').glob('*.h'))
        paths += list((implementation / 'common').glob('*.c'))
        paths += list((implementation / 'third_party').rglob('*.h'))
        paths += [implementation / 'scripts/gen_compile_commands.py']
    return {str(path.relative_to(APPENDIX)): hashlib.sha256(path.read_bytes()).hexdigest()
            for path in sorted(set(paths))}


def refresh(output, powershell=None):
    powershell = powershell or shutil.which('pwsh') or shutil.which('powershell')
    if not powershell:
        raise RuntimeError('PowerShell is required (pwsh or powershell on PATH)')
    output = Path(output).resolve()
    output.mkdir(parents=True, exist_ok=False)
    manifest_path = output / 'manifest.json'
    manifest = dict(status='running', started_utc=datetime.now(timezone.utc).isoformat(),
                    python=sys.version, interpreter=sys.executable, commands=[], tool_versions={})

    def save_manifest():
        manifest_path.write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')

    def run(command, name):
        command = [str(arg) for arg in command]
        log = output / (name + '.log')
        record = dict(command=command, cwd=str(APPENDIX), log=log.name)
        manifest['commands'].append(record)
        save_manifest()
        print(f'Running {name}', flush=True)
        with log.open('w', encoding='utf-8') as stream:
            result = subprocess.run(command, cwd=APPENDIX, stdout=stream, stderr=subprocess.STDOUT)
        record['returncode'] = result.returncode
        if result.returncode:
            raise RuntimeError(f'{name} failed (exit {result.returncode}); see {log}')
        return log.read_text(encoding='utf-8')

    shell = [powershell, '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File']
    try:
        save_manifest()
        run([sys.executable, '-c', 'import lizard, numpy, matplotlib'], 'dependencies')
        tools = {'scc': find_scc(), 'clang-tidy': shutil.which('clang-tidy')}
        if not tools['clang-tidy']:
            candidate = Path('C:/Program Files/LLVM/bin/clang-tidy.exe')
            tools['clang-tidy'] = str(candidate) if candidate.is_file() else None
        for name, executable in tools.items():
            if not executable:
                raise RuntimeError(f'{name} was not found')
            manifest['tool_versions'][name] = run([executable, '--version'], name + '-version').strip()
        manifest['tool_versions']['lizard'] = run([sys.executable, '-m', 'lizard', '--version'], 'lizard-version').strip()
        manifest['tool_versions']['powershell'] = run([powershell, '-NoProfile', '-Command', '$PSVersionTable.PSVersion.ToString()'], 'powershell-version').strip()
        try:
            revision = subprocess.run(['git', '-C', str(APPENDIX), 'rev-parse', 'HEAD'], capture_output=True, text=True)
            manifest['source_revision'] = revision.stdout.strip() if revision.returncode == 0 else None
        except OSError:
            manifest['source_revision'] = None
        manifest['input_sha256'] = input_hashes()
        metrics = output / 'E_metrics'
        raw = metrics / 'raw_metrics'
        raw.mkdir(parents=True)
        merged = []
        for project in PROJECTS:
            destination = raw / project
            destination.mkdir()
            run(shell + [SCRIPTS / 'run_metrics.ps1', '-Root', APPENDIX / 'C_implementations' / project,
                         '-Python', sys.executable, '-Csv', '-CsvDir', destination, '-NoSave'], project + '-measure')
            comparison = destination / 'comparison.csv'
            run([sys.executable, SCRIPTS / 'compare_variants.py', '--csv-dir', destination,
                 '--repo', project, '--out', comparison], project + '-compare')
            rows = validate_comparison(read_csv(comparison), project)
            write_csv(destination / 'cognitive_macro_comparison.csv', macro_comparison(rows))
            merged.extend(rows)
        if input_hashes() != manifest['input_sha256']:
            raise RuntimeError('Measurement inputs changed during this run; refusing to merge')
        write_csv(raw / 'comparison_all.csv', merged)
        mapping = output / 'B_setup/benchmark_specifications'
        mapping.mkdir(parents=True)
        shutil.copy2(APPENDIX / 'B_setup/benchmark_specifications/mapping.csv', mapping / 'mapping.csv')
        waits = metrics / 'ordered_waits'
        waits.mkdir()
        shutil.copy2(APPENDIX / 'E_metrics/ordered_waits/ordered_waits_by_implementation.csv', waits)
        shutil.copytree(APPENDIX / 'E_metrics/figure_scripts', metrics / 'figure_scripts', ignore=shutil.ignore_patterns('__pycache__'))
        paper = metrics / 'heatmap/paper'
        paper.mkdir(parents=True)
        for name in ('plot_paper_figures.py', 'README.md'):
            shutil.copy2(APPENDIX / 'E_metrics/heatmap/paper' / name, paper / name)
        summary = metrics / 'measurement_scripts'
        summary.mkdir()
        shutil.copy2(SCRIPTS / 'analyze_ordered_waits.ps1', summary)
        run(shell + [summary / 'analyze_ordered_waits.ps1'], 'wait-summary')
        run([sys.executable, metrics / 'figure_scripts/plot_comparison.py'], 'comparison-figures')
        run([sys.executable, metrics / 'figure_scripts/plot_wait_order_heatmap.py'], 'wait-heatmap')
        run(shell + [metrics / 'figure_scripts/plot_ordered_waits_improvement.ps1'], 'wait-improvement-figure')
        run([sys.executable, paper / 'plot_paper_figures.py'], 'paper-figures')
        manifest.update(status='complete', cases=75, finished_utc=datetime.now(timezone.utc).isoformat())
        save_manifest()
        print(f'Complete: {output}\nCompare E_metrics/raw_metrics and figures in this bundle with the retained appendix results.')
    except Exception as error:
        manifest.update(status='failed', error=str(error), finished_utc=datetime.now(timezone.utc).isoformat())
        save_manifest()
        raise
    return output


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output-dir', type=Path, default=APPENDIX / '_metrics_refresh' / datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ'))
    parser.add_argument('--powershell', help='PowerShell executable override')
    args = parser.parse_args(argv)
    try:
        refresh(args.output_dir, args.powershell)
    except (OSError, RuntimeError, ValueError, KeyError) as error:
        parser.exit(1, f'Error: {error}\n')


if __name__ == '__main__':
    main()
