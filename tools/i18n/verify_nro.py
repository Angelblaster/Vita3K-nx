#!/usr/bin/env python3
"""Checks that built files hold the Korean text of the sources.

    python3 tools/i18n/verify_nro.py <launcher> <core> [<core> ...]

<launcher> is the file built from switch-launcher (Vita3K.nro), <core> the emulator it carries
(romfs/emu/Vita3K.nro). Every Korean text of the launcher table has to be in the first, and every text of the
Korean catalog and of the installer screen in one of the others. A build that took an old core from a cache,
or lost a table on the way, links all the same; this is what notices.

tests/run.sh runs it on the host test programs, which are built from the same sources.
"""
import json
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import cpp_strings  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parents[2]
LAUNCHER_TABLE = ROOT / 'switch-launcher' / 'source' / 'localization_ko.cpp'
CATALOG = ROOT / 'i18n' / 'lang' / 'overlay_ko.json'
INSTALLER_TABLE = ROOT / 'vita3k' / 'switch' / 'switch_installer_text.cpp'


def has_hangul(text):
    return any('가' <= char <= '힣' for char in text)


def table_texts(path, declaration):
    """The Korean texts of a table of { "message", "Korean", ... } rows."""
    rows = cpp_strings.table_rows(path.read_text(encoding='utf-8'), declaration)
    return [strings[1] for strings, _ in rows if len(strings) > 1]


def missing_from(texts, binaries):
    return [text for text in texts if not any(text.encode('utf-8') in binary for binary in binaries)]


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    launcher = pathlib.Path(sys.argv[1]).read_bytes()
    cores = [pathlib.Path(path).read_bytes() for path in sys.argv[2:]]

    launcher_texts = table_texts(LAUNCHER_TABLE, 'KOREAN_ENTRIES[]')
    catalog = json.loads(CATALOG.read_text(encoding='utf-8'))
    catalog_texts = [entry['message'] for entry in catalog.values()]
    installer_texts = [text for declaration in ('k_korean[]', 'k_korean_names[]', 'k_korean_counts[]')
                       for text in table_texts(INSTALLER_TABLE, 'constexpr Rule ' + declaration)]

    failed = False
    for name, texts, binaries, least in (
            ('launcher table', launcher_texts, [launcher], 800),
            ('catalog of the core', catalog_texts, cores, 90),
            ('installer screen', installer_texts, cores, 60)):
        korean = [text for text in texts if has_hangul(text)]
        missing = missing_from(korean, binaries)
        print(f'{name}: {len(korean) - len(missing)} of {len(korean)} Korean texts found')
        for text in missing[:10]:
            print(f'  missing: {json.dumps(text, ensure_ascii=False)}')
        # a table that came out nearly empty means the sources were not read the right way
        if missing or len(korean) < least:
            failed = True
    if failed:
        print('the built files do not hold the Korean text of the sources')
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
