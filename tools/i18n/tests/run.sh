#!/usr/bin/env bash
# Checks and host tests of the Korean translation. No console and no devkitPro needed:
#
#   bash tools/i18n/tests/run.sh [directory for pictures]
#
# It needs g++, python3 3.12 or later (for generate_lang_catalog.py), the stb submodule
# (git submodule update --init --depth 1 external/stb) and two fonts, a Latin one and one with Hangul.
# LATIN_FONT and KOREAN_FONT name them; the defaults are where Debian and Ubuntu put DejaVu Sans
# (fonts-dejavu-core) and Noto Sans CJK (fonts-noto-cjk).
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
tests="$root/tools/i18n/tests"
latin="${LATIN_FONT:-/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf}"
korean="${KOREAN_FONT:-/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc}"
pictures="${1:-}"
cxx="${CXX:-g++}"

for file in "$latin" "$korean" "$root/external/stb/stb_truetype.h"; do
  [ -f "$file" ] || { echo "missing: $file" >&2; exit 1; }
done
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
[ -z "$pictures" ] || mkdir -p "$pictures"

echo "== launcher: Korean table against the sources"
python3 "$root/tools/i18n/check_launcher_ko.py" --dump-pairs "$work/pairs.bin"

echo "== launcher: the table as the compiler sees it"
"$cxx" -std=gnu++17 -O1 -Wall -Wextra -I"$tests/host" -I"$root/switch-launcher/source" \
  "$tests/test_launcher_table.cpp" "$root/switch-launcher/source/localization.cpp" \
  "$root/switch-launcher/source/localization_ko.cpp" -o "$work/test_launcher_table"
"$work/test_launcher_table" "$work/pairs.bin"

echo "== core: language catalogs"
mkdir -p "$work/generated"
python3 "$root/tools/i18n/generate_lang_catalog.py" --input-dir "$root/i18n/lang" \
  --strings-def "$root/vita3k/lang/include/lang/strings.def" \
  --output-header "$work/generated/generated_catalog.h" --output-source "$work/generated/generated_catalog.cpp"

echo "== core: table of common Hangul syllables"
python3 "$tests/check_hangul_common.py"

echo "== core: compact glyph pages of the overlay font"
# the font names the overlay looks for in the firmware font directory
mkdir -p "$work/fonts"
ln -s "$latin" "$work/fonts/ltn0.pvf"
ln -s "$korean" "$work/fonts/kr0.pvf"
"$cxx" -std=gnu++23 -O1 -w -I"$tests/host" -I"$root/vita3k/overlay/include" -I"$root/vita3k/util/include" \
  -I"$root/vita3k/lang/include" -I"$work/generated" -I"$root/external/stb" \
  "$tests/test_overlay_font.cpp" "$root/vita3k/overlay/src/font.cpp" "$root/vita3k/lang/src/lang.cpp" \
  "$work/generated/generated_catalog.cpp" -o "$work/test_overlay_font"
"$work/test_overlay_font" "$work/fonts" ${pictures:+"$pictures"}

echo "== core: text of the installer screen"
"$cxx" -std=gnu++23 -O1 -w -I"$root/external/stb" -I"$root/vita3k/switch" \
  "$tests/test_installer_text.cpp" "$root/vita3k/switch/switch_installer_text.cpp" -o "$work/test_installer_text"
"$work/test_installer_text" "$latin" "$korean" ${pictures:+"$pictures"}

echo "== built files hold the Korean text (the check of the release, tried on the test programs)"
python3 "$root/tools/i18n/verify_nro.py" "$work/test_launcher_table" "$work/test_overlay_font" "$work/test_installer_text"

echo "all checks passed"
