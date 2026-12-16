import io
import json
import sys
import tempfile
import unittest
from collections import Counter
from contextlib import redirect_stdout
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import run_clang_tidy as tidy


class ClangTidyTests(unittest.TestCase):

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)

        self.root = Path(self.temp.name).resolve()

        patcher = patch.object(tidy, 'ROOT', self.root)
        patcher.start()
        self.addCleanup(patcher.stop)

    def test_deduplicate_header_diagnostics(self):
        header = self.root / 'include' / 'test.hpp'

        message = (
            "invalid case style for variable 'someValue' "
            "[readability-identifier-naming]"
        )

        first = f'{header}:10:5: error: {message}'
        second = f'../include/test.hpp:10:5: error: {message}'

        found, _ = tidy.parse_output(first, self.root)

        repeated, _ = tidy.parse_output(
            second,
            self.root / 'build'
        )

        counts = Counter(found + repeated)

        self.assertEqual(len(counts), 1)

        diagnostic = next(iter(counts))

        self.assertEqual(counts[diagnostic], 2)
        self.assertEqual(diagnostic.file, 'include/test.hpp')
        self.assertEqual(diagnostic.category, 'variable')

    def test_distinct_locations(self):
        output = (
            'test.cpp:4:2: error: problem\n'
            'test.cpp:5:2: error: problem'
        )

        diagnostics, _ = tidy.parse_output(output, self.root)

        self.assertEqual(len(set(diagnostics)), 2)

    def test_compiler_errors_and_unlocated_errors(self):
        output = (
            "test.cpp:3:7: fatal error: 'missing.hpp' file not found\n"
            "error: invalid configuration"
        )

        diagnostics, unlocated = tidy.parse_output(
            output,
            self.root
        )

        self.assertEqual(diagnostics[0].severity, 'fatal error')

        self.assertEqual(
            unlocated,
            ['error: invalid configuration']
        )

    def test_ignore_noise_and_notes(self):
        output = (
            '80489 warnings generated.\n'
            'test.cpp:2:1: note: declared here\n'
            '  | example'
        )

        self.assertEqual(
            tidy.parse_output(output, self.root),
            ([], [])
        )

    def test_load_sources_and_filter(self):
        database = self.root / 'compile_commands.json'

        files = [
            'src/a.cpp',
            'src/a.cpp',
            'src/b.cpp',
            'vendor/test.cpp',
            'build/generated.cpp'
        ]

        database.write_text(
            json.dumps([
                {
                    'directory': str(self.root),
                    'file': file
                }
                for file in files
            ]),
            encoding='utf-8'
        )

        sources = tidy.load_sources(
            database,
            [self.root / 'src']
        )

        self.assertEqual(
            list(sources),
            [
                self.root / 'src/a.cpp',
                self.root / 'src/b.cpp'
            ]
        )

        self.assertEqual(
            len(tidy.load_sources(database, [])),
            2
        )

        self.assertEqual(
            list(tidy.load_sources(
                database,
                [self.root / 'src/b.cpp']
            )),
            [self.root / 'src/b.cpp']
        )

    def test_failed_process(self):
        with patch.object(
            tidy.subprocess,
            'run',
            side_effect=OSError('not available')
        ):
            _, code, output = tidy.analyze_source(
                'clang-tidy',
                self.root,
                self.root / 'test.cpp',
                self.root
            )

        self.assertNotEqual(code, 0)
        self.assertIn('Unable to execute clang-tidy', output)

    def test_summary_and_raw_log(self):
        database = self.root / 'compile_commands.json'

        database.write_text(
            json.dumps([
                {
                    'directory': str(self.root),
                    'file': file
                }
                for file in ['a.cpp', 'b.cpp']
            ]),
            encoding='utf-8'
        )

        diagnostic = 'test.hpp:10:5: error: invalid identifier'

        def analyze(executable, build_directory, source, directory):
            return source, 1, '80489 warnings generated.\n' + diagnostic

        output = io.StringIO()

        with (
            patch.object(
                sys,
                'argv',
                [
                    'run_clang_tidy.py',
                    '--build-dir',
                    str(self.root)
                ]
            ),
            patch.object(
                tidy.shutil,
                'which',
                return_value='clang-tidy'
            ),
            patch.object(
                tidy,
                'analyze_source',
                side_effect=analyze
            ),
            redirect_stdout(output)
        ):
            self.assertEqual(tidy.main(), 1)

        self.assertIn('Unique diagnostics: 1', output.getvalue())
        self.assertIn('Duplicate diagnostics: 1', output.getvalue())

        self.assertNotIn(
            '80489 warnings generated.',
            output.getvalue()
        )

        raw = (
            self.root / 'clang-tidy-raw.log'
        ).read_text(encoding='utf-8')

        self.assertEqual(raw.count(diagnostic), 2)


if __name__ == '__main__':
    unittest.main()