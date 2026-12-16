import argparse
import bisect
import re
import sys
from pathlib import Path


HEADERS = {'.h', '.hh', '.hpp', '.hxx', '.inl', '.tpp'}
EXTENSIONS = HEADERS | {'.c', '.cc', '.cpp', '.cxx'}

TOKEN = re.compile(
    r'(?P<raw>(?:u8|u|U|L)?R"(?P<delimiter>[^()\\\s]{0,16})\((?s:.*?)\)(?P=delimiter)")'
    r'|(?P<quoted>(?:u8|u|U|L)?(?:"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'))'
    r'|(?P<line_comment>//[^\n]*)'
    r'|(?P<block_comment>/\*(?s:.*?)\*/)'
    r'|(?:[0-9]|\.[0-9])(?:[a-zA-Z0-9_.]|\'[a-zA-Z0-9_]|(?<=[eEpP])[+-])*'
    r'|[a-zA-Z_][a-zA-Z0-9_]*'
)

DIRECTIVE = re.compile(
    r'^\s*#\s*(if|ifdef|ifndef|elif|else|endif|define)\b'
)

IDENTIFIER = r'[a-zA-Z_][a-zA-Z0-9_]*'

EXEMPT_COMMENT = re.compile(
    r'^(?:namespace\b|NOLINT\b|NOLINT(?:NEXTLINE|BEGIN|END)\b|clang-format\b|'
    r'IWYU\s+pragma\b|SPDX-|copyright\b|style-check:\s*ignore-next-line\b|@|\\)',
    re.IGNORECASE
)


def splice_lines(source):
    chunks = []
    line_map = []
    continued = False

    for number, line in enumerate(source.splitlines(keepends=True), 1):
        if not continued:
            line_map.append(number)

        continued = line.endswith('\\\n')
        chunks.append(line[:-2] if continued else line)

    return ''.join(chunks), line_map


def mask(value):
    return ''.join('\n' if char == '\n' else ' ' for char in value)


def scan(source):
    code = list(source)
    syntax = list(source)
    comments = []

    for match in TOKEN.finditer(source):
        start, end = match.span()

        if match.lastgroup in ('line_comment', 'block_comment'):
            code[start:end] = mask(match.group())
            syntax[start:end] = mask(match.group())
            comments.append(match)
        elif match.lastgroup in ('raw', 'quoted'):
            syntax[start:end] = mask(match.group())

    return (
        ''.join(code).split('\n'),
        ''.join(syntax).split('\n'),
        comments
    )


def check_source(source, is_header=False):
    source, line_map = splice_lines(source)
    original = source.split('\n')
    code, syntax, comments = scan(source)
    newline_offsets = [match.start() for match in re.finditer('\n', source)]
    issues = []

    def line_index(offset):
        return bisect.bisect_left(newline_offsets, offset)

    ignored = {
        line_index(comment.start()) + 1
        for comment in comments
        if comment.group().strip() == "// style-check: ignore-next-line"
    }

    def report(index, message):
        if index not in ignored:
            issues.append((line_map[index], message))

    def normalized(value):
        return re.sub(r'\s+', ' ', value.strip())

    def condition_key(value):
        # Ignore spacing between preprocessor tokens without merging identifiers
        return re.findall(r'[a-zA-Z_][a-zA-Z0-9_]*|\d+|[^\s]', value)

    line_comments = {
        line_index(comment.start()): comment.group()[2:].strip()
        for comment in comments
        if comment.lastgroup == 'line_comment'
    }

    # Identify conventional header guards
    nonempty = [index for index, line in enumerate(code) if line.strip()]
    guard_line = None

    if is_header and len(nonempty) >= 3:
        first, second = nonempty[:2]

        guard = re.fullmatch(
            r'\s*#\s*ifndef\s+(' + IDENTIFIER + r')\s*',
            code[first]
        )

        if guard:
            closes_with_endif = re.match(
                r'^\s*#\s*endif\b',
                code[nonempty[-1]]
            )

            defines_guard = re.fullmatch(
                r'\s*#\s*define\s+' + re.escape(guard[1]) + r'\s*',
                code[second]
            )

            if closes_with_endif and defines_guard:
                guard_line = first

    # Validate preprocessor conditions
    stack = []
    endif_lines = set()

    for index, line in enumerate(syntax):
        directive = DIRECTIVE.match(line)

        if not directive:
            continue

        kind = directive[1]
        condition = normalized(code[index][directive.end():])

        if kind in ('if', 'ifdef', 'ifndef'):
            expected = condition

            if kind == 'ifndef' and index != guard_line:
                expected = f'!defined({condition})'

            stack.append((index, expected))

        elif kind == 'endif':
            endif_lines.add(index)

            if not stack:
                report(index, 'Unmatched #endif')
                continue

            _, expected = stack.pop()
            actual = line_comments.get(index, '')

            if condition_key(actual) != condition_key(expected) or not actual:
                report(index, f'Expected #endif // {expected}')

    for index, expected in stack:
        report(index, f'Unclosed preprocessor condition: {expected}')

    # Validate implementation comments
    for comment in comments:
        start = line_index(comment.start())
        end = line_index(comment.end() - 1)
        value = comment.group()

        if value.startswith(('///', '//!', '/**', '/*!')):
            continue

        body = value[2:] if comment.lastgroup == 'line_comment' else value[2:-2]
        body = body.strip()

        if start in endif_lines or not body or EXEMPT_COMMENT.match(body):
            continue

        if body.endswith('.'):
            report(end, 'Do not end implementation comments with a full stop')

        # Only check standalone comments followed by code
        before = source[source.rfind('\n', 0, comment.start()) + 1:comment.start()]

        line_end = source.find('\n', comment.end())
        after = source[comment.end():line_end if line_end != -1 else len(source)]

        if before.strip() or after.strip():
            continue

        next_line = end + 1

        while next_line < len(original) and not original[next_line].strip():
            next_line += 1

        if next_line == end + 1 or next_line >= len(original):
            continue

        if not code[next_line].strip():
            continue

        if re.match(r'^\s*(?:[}\])]|#\s*(?:endif|else|elif)\b)', code[next_line]):
            continue

        report(end, 'Remove blank lines between a comment and the code it describes')

    return sorted(issues)

def test_bare_header_guard(self):
    source = '''#ifndef DATA_BUFFER_HPP
#define DATA_BUFFER_HPP

class DataBuffer;

#endif DATA_BUFFER_HPP
'''

    expected = '''#ifndef DATA_BUFFER_HPP
#define DATA_BUFFER_HPP

class DataBuffer;

#endif // DATA_BUFFER_HPP
'''

    self.assertEqual(fix_source(source, True), expected)
    self.assertEqual(check_source(expected, True), [])


def test_bare_conditional_identifier(self):
    source = '''#ifdef ENABLE_LOGGING
initialize_logging();
#endif ENABLE_LOGGING
'''

    expected = '''#ifdef ENABLE_LOGGING
initialize_logging();
#endif // ENABLE_LOGGING
'''

    self.assertEqual(fix_source(source), expected)
    self.assertEqual(check_source(expected), [])

def main():
    parser = argparse.ArgumentParser(description='Check C and C++ source style')
    parser.add_argument('files', nargs='+', type=Path)
    args = parser.parse_args()

    failed = False

    for path in args.files:
        if path.suffix.lower() not in EXTENSIONS:
            continue

        try:
            source = path.read_text(encoding='utf-8-sig')
        except (OSError, UnicodeError) as error:
            print(f'{path}: {error}', file=sys.stderr)
            failed = True
            continue

        for line, message in check_source(source, path.suffix.lower() in HEADERS):
            print(f'{path}:{line}: {message}')
            failed = True

    return int(failed)


if __name__ == '__main__':
    sys.exit(main())