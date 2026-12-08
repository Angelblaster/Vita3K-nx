#!/usr/bin/env python3
"""The table of common Hangul syllables (vita3k/overlay/include/overlay/hangul_common.h) has to hold every
syllable of KS X 1001 once and nothing else. Its order is free: the more common a syllable, the sooner."""
import pathlib
import re
import sys

header = pathlib.Path(__file__).resolve().parents[3] / 'vita3k/overlay/include/overlay/hangul_common.h'
table = ''.join(re.findall(r'^\s*U"([^"]*)";?$', header.read_text(encoding='utf-8'), re.MULTILINE))

# Python writes the syllables outside the set as a sequence of eight bytes (KS X 1001:1998, annex 3)
expected = {chr(code) for code in range(0xAC00, 0xD7A4) if len(chr(code).encode('euc_kr')) == 2}

problems = []
if len(expected) != 2350:
    problems.append(f'the codec gives {len(expected)} syllables for KS X 1001, not 2350')
if len(table) != len(set(table)):
    twice = sorted({c for c in table if table.count(c) > 1})
    problems.append(f'given twice: {"".join(twice)}')
if set(table) - expected:
    problems.append(f'not in KS X 1001: {"".join(sorted(set(table) - expected))}')
if expected - set(table):
    problems.append(f'missing: {"".join(sorted(expected - set(table)))}')

if problems:
    print('\n'.join(problems))
    sys.exit(1)
print(f'common Hangul syllables: {len(table)}, the set of KS X 1001')
