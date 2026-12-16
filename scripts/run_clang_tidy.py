import argparse
import json
import os
import re
import shutil
import subprocess
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor, as_completed
from dataclasses import dataclass
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]

SOURCE_EXTENSIONS = {'.c', '.cc', '.cpp', '.cxx'}

EXCLUDED_DIRECTORIES = {
    'build',
    'third_party',
    'third-party',
    'external',
    'vendor',
    'generated',
    'vcpkg_installed'
}

DIAGNOSTIC = re.compile(
    r'^(.+?):(\d+)(?::(\d+))?: (fatal error|error|warning): (.+)$'
)

GLOBAL_DIAGNOSTIC = re.compile(
    r'^(?:clang-tidy(?:\.exe)?: )?(?:fatal error|error|warning): .+$'
)

NAMING_CATEGORY = re.compile(r"invalid case style for (.+?) '")


@dataclass(frozen=True, order=True)
class Diagnostic:
    file: str
    line: int
    column: int
    severity: str
    message: str

    @property
    def category(self):
        if 'readability-identifier-naming' in self.message:
            match = NAMING_CATEGORY.search(self.message)
            if match:
                return match[1]

        if self.message.endswith(']') and ' [' in self.message:
            return self.message.rsplit(' [', 1)[-1][:-1]

        return self.severity


def canonical_file(filename, directory):
    path = (directory / filename).resolve()

    if path.is_relative_to(ROOT):
        path = path.relative_to(ROOT)

    return os.path.normcase(str(path)).replace(os.sep, '/')


def parse_output(output, directory):
    diagnostics = []
    unlocated = []

    for line in output.splitlines():
        match = DIAGNOSTIC.match(line)

        if match:
            file, row, column, severity, message = match.groups()

            diagnostics.append(Diagnostic(
                canonical_file(file, directory),
                int(row),
                int(column or 0),
                severity,
                message
            ))

        elif GLOBAL_DIAGNOSTIC.match(line):
            unlocated.append(line)

    return diagnostics, unlocated


def is_first_party(path):
    if not path.is_relative_to(ROOT):
        return False

    for part in path.relative_to(ROOT).parts:
        name = part.lower()

        if name in EXCLUDED_DIRECTORIES or name.startswith('build-'):
            return False

    return path.suffix.lower() in SOURCE_EXTENSIONS


def load_sources(database_path, filters):
    database = json.loads(database_path.read_text(encoding='utf-8'))

    sources = {}

    for entry in database:
        directory = Path(entry['directory']).resolve()
        path = (directory / entry['file']).resolve()

        if not is_first_party(path):
            continue

        if filters and not any(
            path == target or path.is_relative_to(target)
            for target in filters
        ):
            continue

        sources.setdefault(path, directory)

    return dict(sorted(sources.items()))


def analyze_source(executable, build_directory, source, directory):
    command = [
        str(executable),
        '-p',
        str(build_directory),
        f'--config-file={ROOT / ".clang-tidy"}',
        '--warnings-as-errors=readability-identifier-naming',
        '--quiet',
        str(source)
    ]

    try:
        result = subprocess.run(
            command,
            cwd=directory,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            encoding='utf-8',
            errors='replace'
        )

        return source, result.returncode, result.stdout

    except OSError as error:
        return source, 1, f'error: Unable to execute clang-tidy: {error}'


def print_report(diagnostics, unlocated, unexplained):
    categories = Counter()
    current_file = None

    print('\nUnique diagnostics')

    if not diagnostics and not unlocated and not unexplained:
        print('  None')

    for diagnostic, count in sorted(diagnostics.items()):
        if diagnostic.file != current_file:
            current_file = diagnostic.file
            print(f'\n{current_file}')

        location = f'{diagnostic.line}:{diagnostic.column}'
        repeated = f' ({count} occurrences)' if count > 1 else ''

        print(
            f'  {location}: {diagnostic.severity}: '
            f'{diagnostic.message}{repeated}'
        )

        categories[diagnostic.category] += 1

    if unlocated:
        print('\nDiagnostics without a source location')

        for message, count in sorted(unlocated.items()):
            print(f'  {message} ({count} occurrences)')

    if unexplained:
        print('\nFailed translation units without a recognized error')

        for source in sorted(unexplained):
            print(f'  {source.relative_to(ROOT)} (see raw log)')

    if categories:
        print('\nDiagnostics by category')

        for category, count in sorted(categories.items()):
            print(f'  {category}: {count}')


def main():
    parser = argparse.ArgumentParser(
        description='Run clang-tidy on first-party source files'
    )

    parser.add_argument(
        'paths',
        nargs='*',
        type=Path,
        help='Source files or directories to analyze'
    )

    parser.add_argument(
        '--build-dir',
        type=Path,
        default=ROOT / 'build' / 'analysis',
        help='Directory containing compile_commands.json'
    )

    parser.add_argument(
        '--clang-tidy',
        default='clang-tidy',
        help='Path to the clang-tidy executable'
    )

    parser.add_argument(
        '--jobs',
        type=int,
        default=min(4, os.cpu_count() or 1),
        help='Number of parallel analysis jobs'
    )

    parser.add_argument(
        '--raw-log',
        type=Path,
        help='Full output log (default: <build-dir>/clang-tidy-raw.log)'
    )

    args = parser.parse_args()

    if args.jobs < 1:
        parser.error('--jobs must be greater than zero')

    executable = shutil.which(args.clang_tidy)

    if executable is None:
        parser.error('clang-tidy executable not found')

    build_directory = args.build_dir.resolve()
    database_path = build_directory / 'compile_commands.json'

    if not database_path.is_file():
        parser.error(f'Compilation database not found: {database_path}')

    try:
        sources = load_sources(
            database_path,
            [path.resolve() for path in args.paths]
        )

    except (OSError, ValueError, KeyError, TypeError) as error:
        parser.error(f'Invalid compilation database: {error}')

    if not sources:
        parser.error('No matching translation units found')

    raw_path = (
        args.raw_log or build_directory / 'clang-tidy-raw.log'
    ).resolve()

    if raw_path == database_path:
        parser.error('Raw log must not overwrite the compilation database')

    diagnostics = Counter()
    unlocated = Counter()
    unexplained = []

    failed = 0
    total = len(sources)

    print(
        f'Analyzing {total} translation units ({args.jobs} parallel jobs)',
        flush=True
    )

    try:
        raw_path.parent.mkdir(parents=True, exist_ok=True)

        with raw_path.open('w', encoding='utf-8', newline='\n') as raw:
            with ThreadPoolExecutor(max_workers=args.jobs) as executor:
                futures = [
                    executor.submit(
                        analyze_source,
                        executable,
                        build_directory,
                        source,
                        directory
                    )
                    for source, directory in sources.items()
                ]

                for index, future in enumerate(as_completed(futures), 1):
                    source, return_code, output = future.result()
                    relative = source.relative_to(ROOT)

                    status = 'PASS' if return_code == 0 else 'FAIL'

                    print(
                        f'[{index}/{total}] {status} {relative}',
                        flush=True
                    )

                    raw.write(
                        f'\n[{index}/{total}] {status} {relative}\n{output}\n'
                    )

                    found, other = parse_output(
                        output,
                        sources[source]
                    )

                    diagnostics.update(found)
                    unlocated.update(other)

                    if return_code != 0:
                        failed += 1

                        if (
                            not any(d.severity.endswith('error') for d in found)
                            and not other
                        ):
                            unexplained.append(source)

    except OSError as error:
        print(f'Unable to write raw log: {error}', file=sys.stderr)
        return 1

    print_report(diagnostics, unlocated, unexplained)

    print('\nSummary')
    print(f'  Translation units analyzed: {total}')
    print(f'  Passed: {total - failed}')
    print(f'  Failed: {failed}')
    print(f'  Diagnostic occurrences: {sum(diagnostics.values())}')
    print(f'  Unique diagnostics: {len(diagnostics)}')
    print(f'  Duplicate diagnostics: {sum(diagnostics.values()) - len(diagnostics)}')
    print(f'  Unlocated diagnostic occurrences: {sum(unlocated.values())}')
    print(f'  Raw log: {raw_path}')

    return int(failed > 0)


if __name__ == '__main__':
    sys.exit(main())