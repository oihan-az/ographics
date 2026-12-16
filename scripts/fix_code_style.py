import argparse
import bisect
import re
import sys
from pathlib import Path

from check_code_style import (
    EXTENSIONS,
    HEADERS,
    EXEMPT_COMMENT,
    check_source,
    scan,
    splice_lines
)


ENDIF_PREFIX = 'Expected #endif // '
PERIOD_ERROR = 'Do not end implementation comments with a full stop'
BLANK_ERROR = 'Remove blank lines between a comment and the code it describes'


def fix_source(source, is_header=False):
    issues = set(check_source(source, is_header))

    lines = source.splitlines(keepends=True)
    spliced, line_map = splice_lines(source)
    logical_lines = spliced.split('\n')
    starts = [0] + [match.end() for match in re.finditer('\n', spliced)]

    _, _, comments = scan(spliced)

    replacements = {}
    removed = set()

    def physical_line(index):
        if index >= len(line_map):
            return None

        number = line_map[index]
        line = lines[number - 1]

        if line.endswith('\\\n'):
            return None

        if line.removesuffix('\n') != logical_lines[index]:
            return None

        return number

    def add_edit(number, start, end, value):
        replacements.setdefault(number, []).append((start, end, value))

    # Fix preprocessor closing comments
    for number, message in issues:
        if not message.startswith(ENDIF_PREFIX):
            continue

        index = bisect.bisect_left(line_map, number)
        if physical_line(index) != number:
            continue

        line = lines[number - 1].removesuffix('\n')

        expected = message[len(ENDIF_PREFIX):]
        
        if not expected or expected.endswith('\\'):
            continue
        
        directive = re.fullmatch(
            r'([ \t]*#[ \t]*endif)'
            r'(?:[ \t]+([a-zA-Z_][a-zA-Z0-9_]*))?'
            r'(?:[ \t]*//[^\n]*)?[ \t]*',
            line
        )
        
        if not directive:
            continue
        
        # Only correct bare identifiers matching the expected condition
        if directive[2] is not None and directive[2] != expected:
            continue

        add_edit(
            number,
            0,
            len(line),
            directive[1] + ' // ' + expected
        )

    # Remove trailing full stops from implementation comments
    for comment in comments:
        start = bisect.bisect_right(starts, comment.start()) - 1
        end = bisect.bisect_right(starts, comment.end() - 1) - 1
        value = comment.group()

        if value.startswith(('///', '//!', '/**', '/*!')):
            continue

        if re.match(r'^\s*#\s*endif\b', logical_lines[start]):
            continue

        body = value[2:] if comment.lastgroup == 'line_comment' else value[2:-2]
        if EXEMPT_COMMENT.match(body.strip()):
            continue

        body_end = body.rstrip()

        if not body_end.endswith('.') or body_end.endswith(('..', '\\.')):
            continue

        if (line_map[end], PERIOD_ERROR) not in issues:
            continue

        offset = comment.start() + 2 + len(body_end) - 1
        index = bisect.bisect_right(starts, offset) - 1
        number = physical_line(index)

        if number is None:
            continue

        column = offset - starts[index]
        add_edit(number, column, column + 1, '')

    # Remove blank lines between comments and their associated code
    for number, message in issues:
        if message != BLANK_ERROR:
            continue

        index = bisect.bisect_left(line_map, number)
        if physical_line(index) != number:
            continue

        following = number

        while following < len(lines) and not lines[following].strip():
            removed.add(following + 1)
            following += 1

    # Apply replacements in reverse order to preserve character offsets
    for number, edits in replacements.items():
        line = lines[number - 1]

        for start, end, value in sorted(edits, reverse=True):
            line = line[:start] + value + line[end:]

        lines[number - 1] = line

    return ''.join(
        line for number, line in enumerate(lines, 1)
        if number not in removed
    )


def main():
    parser = argparse.ArgumentParser(
        description='Fix mechanical C and C++ style violations'
    )

    parser.add_argument(
        '--apply',
        action='store_true',
        help='Write changes to source files'
    )

    parser.add_argument('files', nargs='+', type=Path)

    args = parser.parse_args()

    changed = 0
    before_count = 0
    remaining_count = 0
    failed = False

    for path in args.files:
        if path.suffix.lower() not in EXTENSIONS:
            continue

        try:
            raw = path.read_bytes()
            encoding = 'utf-8-sig' if raw.startswith(b'\xef\xbb\xbf') else 'utf-8'
            source = raw.decode(encoding).replace('\r\n', '\n')

            is_header = path.suffix.lower() in HEADERS

            before = check_source(source, is_header)
            fixed = fix_source(source, is_header)
            remaining = check_source(fixed, is_header)

            before_count += len(before)
            remaining_count += len(remaining)

            if source != fixed:
                if args.apply:
                    path.write_bytes(fixed.encode(encoding))

                changed += 1
                print(f'{path}: {len(before)} -> {len(remaining)} violations')

            for number, message in remaining:
                print(f'{path}:{number}: {message}')

        except (OSError, UnicodeError) as error:
            print(f'{path}: {error}', file=sys.stderr)
            failed = True

    print(f'{changed} files {"updated" if args.apply else "would change"}')
    print(f'Violations: {before_count} -> {remaining_count}')

    return int(failed or remaining_count > 0)


if __name__ == '__main__':
    sys.exit(main())