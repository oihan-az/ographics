import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from check_code_style import check_source


class CodeStyleTests(unittest.TestCase):

    def test_valid_header(self):
        source = '''// Public declarations
#ifndef UTILITIES_FILE_HPP
#define UTILITIES_FILE_HPP
#ifdef ENABLE_LOGGING
void log();
#else
void noop();
#endif // ENABLE_LOGGING
#endif // UTILITIES_FILE_HPP
'''

        self.assertEqual(check_source(source, is_header=True), [])

    def test_nested_conditions(self):
        source = '''#ifndef FEATURE
#if defined(A) && \\
    defined(B)
#endif // defined(A)&&defined(B)
#endif // !defined(FEATURE)
'''

        self.assertEqual(check_source(source), [])

    def test_missing_and_wrong_endif_comments(self):
        source = '#ifdef A\n#ifdef B\n#endif // A\n#endif\n'

        self.assertEqual(
            check_source(source),
            [
                (3, 'Expected #endif // B'),
                (4, 'Expected #endif // A')
            ]
        )

    def test_unmatched_conditions(self):
        self.assertEqual(
            check_source('#endif\n'),
            [(1, 'Unmatched #endif')]
        )

        self.assertEqual(
            check_source('#ifdef A\n'),
            [(1, 'Unclosed preprocessor condition: A')]
        )

    def test_comments(self):
        source = '// Describe the operation.\n\nint value = 0; // Initial value.\n'

        self.assertEqual(
            check_source(source),
            [
                (1, 'Do not end implementation comments with a full stop'),
                (1, 'Remove blank lines between a comment and the code it describes'),
                (3, 'Do not end implementation comments with a full stop')
            ]
        )

    def test_comment_group(self):
        source = '''// Validate the input
// before storing it
{
    validate();
}
'''

        self.assertEqual(check_source(source), [])

    def test_literals(self):
        source = '''const auto count = 1'000;
const auto url = "https://example.com/a.";
const auto slash = '/';
const auto text = R"tag(
#ifdef NOT_A_DIRECTIVE
// Not a comment.
)tag";
/*
#if NOT_A_DIRECTIVE
*/
'''

        self.assertEqual(check_source(source), [])

    def test_documentation_and_machine_comments(self):
        source = '''/// Public documentation.

void process(); // NOLINT(readability-identifier-naming)
// clang-format off

int x = 0;
// clang-format on
'''

        self.assertEqual(check_source(source), [])

    def test_explicit_exception(self):
        source = '''// style-check: ignore-next-line
// Intentional exception.

int value = 0;
'''

        self.assertEqual(check_source(source), [])

    def test_block_comments(self):
        source = '/* Intentional comment. */\n\nint value = 0;\n'

        self.assertEqual(len(check_source(source)), 2)


if __name__ == '__main__':
    unittest.main()