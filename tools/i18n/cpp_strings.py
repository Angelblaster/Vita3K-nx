"""String literals of C++ sources, for the translation checks.

Adjacent literals are joined the way the compiler joins them, and DEKO3D_NAME (localization.h) counts as the
literal it expands to on the Switch.
"""
import re

RENDERER_NAME = 'Deko3D'

_ESCAPES = {'n': '\n', 't': '\t', 'r': '\r', '"': '"', '\\': '\\', "'": "'", '0': '\0', 'a': '\a', 'e': '\x1b'}


def strip_comments(source):
    """The source with comments blanked out. Line numbers stay the same."""
    out = []
    position = 0
    length = len(source)
    while position < length:
        char = source[position]
        raw = _RAW.match(source, position) if char == 'R' else None
        if raw:
            out.append(raw.group(0))
            position = raw.end()
        elif char in '"\'':
            end = position + 1
            while end < length and source[end] != char:
                end += 2 if source[end] == '\\' else 1
            out.append(source[position:end + 1])
            position = end + 1
        elif source.startswith('//', position):
            end = source.find('\n', position)
            position = length if end < 0 else end
        elif source.startswith('/*', position):
            end = source.find('*/', position)
            end = length - 2 if end < 0 else end
            out.append('\n' * source.count('\n', position, end + 2))
            position = end + 2
        else:
            out.append(char)
            position += 1
    return ''.join(out)


def unescape(body):
    """The value of the body of a string literal. The sources hold UTF-8, so no \\x or \\u handling is needed
    beyond the simple forms."""
    out = []
    position = 0
    while position < len(body):
        char = body[position]
        if char != '\\':
            out.append(char)
            position += 1
            continue
        following = body[position + 1]
        if following == 'x':
            digits = re.match(r'[0-9a-fA-F]+', body[position + 2:]).group(0)
            out.append(chr(int(digits, 16) & 0xff))
            position += 2 + len(digits)
        elif following in '01234567':
            digits = re.match(r'[0-7]{1,3}', body[position + 1:]).group(0)
            out.append(chr(int(digits, 8)))
            position += 1 + len(digits)
        else:
            out.append(_ESCAPES.get(following, following))
            position += 2
    return ''.join(out)


_RAW = re.compile(r'R"([^()\\\s]{0,16})\((.*?)\)\1"', re.S)

_TOKEN = re.compile(
    r'R"(?P<delimiter>[^()\\\s]{0,16})\((?P<raw>.*?)\)(?P=delimiter)"'   # a raw string literal
    r'|"(?P<body>(?:[^"\\\n]|\\.)*)"'                                  # a string literal
    r"|'(?:[^'\\\n]|\\.)*'"           # a character literal
    r'|\bDEKO3D_NAME\b'
    r'|[A-Za-z_][A-Za-z0-9_]*'
    r'|\S', re.S)


def _value(match):
    """The value of a token that is a string literal, or None."""
    if match.group('raw') is not None:
        return match.group('raw')
    if match.group('body') is not None:
        return unescape(match.group('body'))
    if match.group(0) == 'DEKO3D_NAME':
        return RENDERER_NAME
    return None


class Literal:
    __slots__ = ('value', 'line', 'start', 'end', 'before')

    def __init__(self, value, line, start, end, before):
        self.value = value
        self.line = line
        self.start = start
        self.end = end
        self.before = before      # the tokens before the literal, nearest last


def literals(source):
    """Every string literal of a source, in order, with the few tokens before it."""
    clean = strip_comments(source)
    found = []
    current = None
    history = []
    line = 1
    position = 0
    for match in _TOKEN.finditer(clean):
        line += clean.count('\n', position, match.start())
        position = match.start()
        token = match.group(0)
        value = _value(match)
        if value is not None:
            if current is None:
                current = Literal(value, line, match.start(), match.end(), tuple(history[-12:]))
            else:
                current.value += value
                current.end = match.end()
            continue
        if current is not None:
            found.append(current)
            history.append('"')
            current = None
        history.append(token)
    if current is not None:
        found.append(current)
    return found


def table_rows(source, declaration):
    """The rows of a table of string literals declared as `declaration ... = { {..}, {..} };`.

    Each row is the list of its strings with the line it starts on.
    """
    clean = strip_comments(source)
    start = clean.index(declaration)
    opening = clean.index('{', clean.index('=', start))
    rows = []
    row = None
    joined = False
    depth = 0
    line = clean.count('\n', 0, opening) + 1
    position = opening
    for match in _TOKEN.finditer(clean, opening):
        line += clean.count('\n', position, match.start())
        position = match.start()
        token = match.group(0)
        value = _value(match)
        if value is not None:
            if joined:
                row[0][-1] += value
            else:
                row[0].append(value)
            joined = True
            continue
        joined = False
        if token == '{':
            depth += 1
            if depth == 2:
                row = ([], line)
        elif token == '}':
            depth -= 1
            if depth == 1:
                rows.append(row)
                row = None
            elif depth == 0:
                break
    return rows
