import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from check_code_style import check_source
from fix_code_style import fix_source


class FixCodeStyleTests(unittest.TestCase):

    def test_header_guard(self):
        source = '''#ifndef DATA_BUFFER_HPP
#define DATA_BUFFER_HPP

class DataBuffer;

#endif
'''

        expected = '''#ifndef DATA_BUFFER_HPP
#define DATA_BUFFER_HPP

class DataBuffer;

#endif // DATA_BUFFER_HPP
'''

        self.assertEqual(fix_source(source, True), expected)
        self.assertEqual(check_source(expected, True), [])

    def test_nested_conditions(self):
        source = '''#ifdef A
#ifdef B
#endif // A
#endif
'''

        expected = '''#ifdef A
#ifdef B
#endif // B
#endif // A
'''

        self.assertEqual(fix_source(source), expected)

    def test_negative_condition(self):
        source = '''#ifndef ENABLE_LOGGING
disable_logging();
#endif
'''

        expected = '''#ifndef ENABLE_LOGGING
disable_logging();
#endif // !defined(ENABLE_LOGGING)
'''

        self.assertEqual(fix_source(source), expected)

    def test_combined_conditions(self):
        source = '''#if defined(A) && defined(B)
initialize();
#endif
'''

        expected = '''#if defined(A) && defined(B)
initialize();
#endif // defined(A) && defined(B)
'''

        self.assertEqual(fix_source(source), expected)

    def test_comment_punctuation(self):
        source = '// Initialize the resources.\ninitialize();\n'
        expected = '// Initialize the resources\ninitialize();\n'

        self.assertEqual(fix_source(source), expected)

    def test_comment_spacing(self):
        source = '// Initialize the resources\n\ninitialize();\n'
        expected = '// Initialize the resources\ninitialize();\n'

        self.assertEqual(fix_source(source), expected)

    def test_combined_comment_violations(self):
        source = '// Initialize the resources.\n\ninitialize();\n'
        expected = '// Initialize the resources\ninitialize();\n'

        self.assertEqual(fix_source(source), expected)

    def test_trailing_comment(self):
        source = 'int value = 0; // Initial value.\n'
        expected = 'int value = 0; // Initial value\n'

        self.assertEqual(fix_source(source), expected)

    def test_block_comment(self):
        source = '/* Initialize the resources. */\n\ninitialize();\n'
        expected = '/* Initialize the resources */\ninitialize();\n'

        self.assertEqual(fix_source(source), expected)

    def test_multiline_block_comment(self):
        source = '/* Preserve the\n * existing data.\n */\nprocess();\n'
        expected = '/* Preserve the\n * existing data\n */\nprocess();\n'

        self.assertEqual(fix_source(source), expected)

    def test_string_literals(self):
        source = '''const auto url = "https://example.com.";
const auto value = 1'000;
const auto text = R"tag(
// Not a comment.

#endif
)tag";
'''

        self.assertEqual(fix_source(source), source)

    def test_documentation_comments(self):
        source = '''/// Public documentation.

/**
 * More documentation.
 */
void initialize();
'''

        self.assertEqual(fix_source(source), source)

    def test_explicit_exception(self):
        source = '''// style-check: ignore-next-line
// Intentional exception.

initialize();
'''

        self.assertEqual(fix_source(source), source)

    def test_preserve_line_continuations(self):
        source = '// Continued \\\ncomment.\n\ninitialize();\n'

        self.assertEqual(fix_source(source), source)

    def test_idempotence(self):
        source = '''#ifdef ENABLE_LOGGING
// Initialize logging.

initialize_logging();
#endif
'''

        fixed = fix_source(source)

        self.assertEqual(fix_source(fixed), fixed)
        self.assertEqual(check_source(fixed), [])


if __name__ == '__main__':
    unittest.main()