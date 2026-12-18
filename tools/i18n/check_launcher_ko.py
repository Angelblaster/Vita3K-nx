#!/usr/bin/env python3
"""Checks the Korean text of the launcher (switch-launcher/source/localization_ko.cpp) against its sources.

It fails when
  - a message of the launcher has neither a Korean text nor a line in launcher_ko_exceptions.txt,
  - a Korean line translates a message that the sources no longer have,
  - a Korean text does not take the same values (%s, %d) in the same order as its message,
  - a Korean text starts or ends differently from its message (spaces, "...", ":", "?"),
  - a Korean text is too long for the help card, which shows seven lines and drops the rest.

Run it from anywhere:  python3 tools/i18n/check_launcher_ko.py

With --dump-pairs FILE it also writes the pairs it read, for tests/test_launcher_table.cpp, which compares them
with the table as the compiler sees it.
"""
import json
import pathlib
import re
import struct
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import cpp_strings  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parents[2]
SOURCES = ROOT / 'switch-launcher' / 'source'
KOREAN_TABLE = SOURCES / 'localization_ko.cpp'
UPSTREAM_TABLE = SOURCES / 'localization.cpp'
EXCEPTIONS = pathlib.Path(__file__).resolve().parent / 'launcher_ko_exceptions.txt'

# Sources that hold no text of the launcher: the tables themselves and the XML library
SKIPPED_SOURCES = re.compile(r'^(localization.*|tinyxml2\..*)$')

# Calls whose text argument is translated when it is drawn
TRANSLATING_CALLS = {
    'tr', 'uiText', 'uiFormat', 'localized', 'Translate', 'toastStatic', 'modalMessageStatic',
    'confirmBoxStatic', 'modalMessage', 'confirmBox', 'drawLocalizedHeader', 'drawSectionHeading',
    'choicePanel', 'showHelpCard', 'promptTextAdvanced',
}

FORMAT_SPEC = re.compile(r'%(?:%|[-+0#]*\d*(?:\.\d+)?(?:hh|h|ll|l|z|j|t)?[diouxXeEfgGcsp])')
UNITS = re.compile(r'\b(?:MB/s|MiB|GiB|MB|GB|Hz)\b')

# The help card: twelve lines of the 20 px font in a popup of 800 px with 28 px insets (showHelpCard in main.cpp)
HELP_LINES = 12
HELP_WIDTH = 800 - 2 * 28
HELP_FONT = 20


def looks_like_text(value):
    """Whether a literal could be a message, as opposed to a key, a path or a format of numbers."""
    if not re.search(r'[A-Za-z]{2,}', value):
        return False
    if re.match(r'https?://|sdmc:|romfs:', value):
        return False
    if re.search(r'<[a-z/]|viewBox|stroke-|\b[a-z-]+="', value):         # markup: the icons of ui_kit.cpp
        return False
    if re.fullmatch(r'[A-Z][A-Za-z0-9]*/[A-Za-z0-9]*', value):          # a key of launcher.ini
        return False
    if not re.search(r'[A-Za-z]{2,}', UNITS.sub('', FORMAT_SPEC.sub('', value))):
        return False                                                     # a format of numbers
    word = value.strip()
    if ' ' not in word:
        if re.fullmatch(r'[a-z0-9_\-./:%+*=&?\[\]{}<>#,"\\]+', word):    # a value, an option, a tag
            return False
        if re.fullmatch(r'[A-Za-z0-9_./\-]+', word) and re.search(r'[a-z0-9][A-Z]|[_./]|\d', word[1:]):
            return False                                                 # an identifier or a file name
    return True


def text_width(text, size):
    """An estimate, on the wide side, of the width of a text in pixels. The fonts of the console are not at hand:
    Hangul and other full-width signs take one em, the Latin letters of the standard font about half."""
    width = 0.0
    for char in text:
        code = ord(char)
        if code >= 0x1100:
            width += 1.0
        elif char == ' ':
            width += 0.30
        elif char.isupper() or char.isdigit():
            width += 0.66
        elif char in 'mw':
            width += 0.85
        elif char in 'iljtfr.,:;\'!|()[]':
            width += 0.36
        else:
            width += 0.56
    return width * size


def wrapped_lines(text, size, width):
    """The number of lines that drawWrapped of main.cpp makes of a text. It breaks at spaces only."""
    lines = 1
    line = ''
    for word in text.split(' '):
        if not word:
            continue
        candidate = word if not line else line + ' ' + word
        if line and text_width(candidate, size) > width:
            lines += 1
            line = word
        else:
            line = candidate
    return lines


def read_exceptions():
    """The messages that have no Korean on purpose, by the heading they stand under."""
    found = {}
    for number, line in enumerate(EXCEPTIONS.read_text(encoding='utf-8').splitlines(), 1):
        line = line.strip()
        if not line or line.startswith('#'):
            continue
        try:
            found[json.loads(line)] = number
        except json.JSONDecodeError as error:
            raise SystemExit(f'{EXCEPTIONS.name}:{number}: not a JSON string: {error}')
    return found


def ending(text):
    for mark in ('...', ':', '?', '.'):
        if text.rstrip().endswith(mark):
            return mark
    return ''


def main():
    problems = []
    korean_rows = cpp_strings.table_rows(KOREAN_TABLE.read_text(encoding='utf-8'), 'KOREAN_ENTRIES[]')
    upstream = [row[0][0] for row in
                cpp_strings.table_rows(UPSTREAM_TABLE.read_text(encoding='utf-8'), 'constexpr Entry ENTRIES[]')]
    exceptions = read_exceptions()

    korean = {}
    for strings, line in korean_rows:
        where = f'{KOREAN_TABLE.name}:{line}'
        if len(strings) != 2:
            problems.append(f'{where}: a line needs the message and its Korean, it has {len(strings)} strings')
            continue
        source, text = strings
        if source in korean:
            problems.append(f'{where}: {source!r} is translated twice')
        korean[source] = (text, where)

    # What the sources say
    in_sources = {}
    stripped = set()
    direct = {}
    for path in sorted(SOURCES.iterdir()):
        if path.suffix not in ('.cpp', '.h') or SKIPPED_SOURCES.match(path.name):
            continue
        for literal in cpp_strings.literals(path.read_text(encoding='utf-8')):
            before = literal.before
            if len(before) >= 2 and before[-2:] == ('#', 'error'):
                continue
            where = f'{path.name}:{literal.line}'
            in_sources.setdefault(literal.value, where)
            stripped.add(literal.value.strip())
            if len(before) >= 2 and before[-1] == '(' and before[-2] in TRANSLATING_CALLS:
                direct.setdefault(literal.value, where)

    # 1. every message has a Korean text or is an exception
    for value, where in in_sources.items():
        if value in korean or value.strip() in korean or value in exceptions:
            continue
        if value in direct or looks_like_text(value):
            problems.append(f'{where}: no Korean for {json.dumps(value, ensure_ascii=False)}')
    for value in upstream:
        if value not in korean and value not in exceptions and looks_like_text(value):
            problems.append(f'{UPSTREAM_TABLE.name}: no Korean for {json.dumps(value, ensure_ascii=False)}')

    # 2. every Korean line and every exception still has its message
    known = set(in_sources) | stripped | set(upstream)
    for source, (text, where) in korean.items():
        if source not in known:
            problems.append(f'{where}: the sources have no message {json.dumps(source, ensure_ascii=False)}')
    for value, number in exceptions.items():
        if value not in known:
            problems.append(f'{EXCEPTIONS.name}:{number}: the sources have no message '
                            f'{json.dumps(value, ensure_ascii=False)}')
        if value in korean:
            problems.append(f'{EXCEPTIONS.name}:{number}: {json.dumps(value, ensure_ascii=False)} has a Korean text')

    # 3. each Korean text fits its message
    for source, (text, where) in korean.items():
        shown = json.dumps(source, ensure_ascii=False)
        if not text.strip():
            problems.append(f'{where}: empty Korean for {shown}')
            continue
        if FORMAT_SPEC.findall(source) != FORMAT_SPEC.findall(text) or source.count('%') != text.count('%'):
            problems.append(f'{where}: the values of {shown} differ: '
                            f'{FORMAT_SPEC.findall(source)} and {FORMAT_SPEC.findall(text)}')
        if (source[:len(source) - len(source.lstrip())] != text[:len(text) - len(text.lstrip())]
                or source[len(source.rstrip()):] != text[len(text.rstrip()):]):
            problems.append(f'{where}: the spaces around {shown} differ')
        if ending(source) in ('...', ':', '?') and ending(source) != ending(text):
            problems.append(f'{where}: {shown} ends with {ending(source)!r}, its Korean does not')
        if '\n' in text or '\t' in text:
            problems.append(f'{where}: the Korean for {shown} holds a line break or a tab')
        lines = wrapped_lines(text, HELP_FONT, HELP_WIDTH)
        if lines > HELP_LINES:
            problems.append(f'{where}: the Korean for {shown} needs about {lines} lines, the help card shows '
                            f'{HELP_LINES}')

    if '--dump-pairs' in sys.argv:
        # the number of pairs, then for each the message and its Korean, each as a length and UTF-8 bytes
        with open(sys.argv[sys.argv.index('--dump-pairs') + 1], 'wb') as out:
            out.write(struct.pack('<I', len(korean_rows)))
            for strings, _ in korean_rows:
                for value in strings[:2]:
                    data = value.encode('utf-8')
                    out.write(struct.pack('<I', len(data)) + data)

    if problems:
        print('\n'.join(problems))
        print(f'\n{len(problems)} problem(s) in the Korean text of the launcher')
        return 1
    print(f'Korean text of the launcher: {len(korean)} messages, {len(exceptions)} exceptions, no problems')
    return 0


if __name__ == '__main__':
    sys.exit(main())
