// Vita3K emulator project
// Copyright (C) 2026 Vita3K team
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

#include "switch_installer_text.h"

// The implementation of stb_truetype is compiled in overlay/src/font.cpp
#include <stb_truetype.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace installer_text {

namespace {

// ---------------------------------------------------------------------------
// Translation
// ---------------------------------------------------------------------------

// A message of the install flow and its Korean. "{}" in the message stands for a name or a number that the
// flow puts there; "{0}", "{1}", "{2}" in the Korean are those values, in the order of the message. A rule
// that is marked `inner` has another message as its value (the reason of a failure) and translates it too.
struct Rule {
    const char *message;
    const char *korean;
    bool inner = false;
};

// Listed from the particular to the general: the first rule that fits a message is used.
constexpr Rule k_korean[] = {
    { "Vita3K - Installer", "Vita3K - 설치" },

    // steps
    { "Scanning folders", "폴더 확인 중" },
    { "Installer unavailable", "설치 기능을 사용할 수 없습니다" },
    { "Nothing to install", "설치할 항목 없음" },
    { "Cleaning up extracted files", "압축을 푼 파일 정리 중" },
    { "Package: {} (decrypting, please wait)", "패키지: {0} (복호화 중입니다. 잠시 기다려 주세요)" },
    { "Folder: {}", "폴더: {0}" },
    { "Decrypting {} from PS Vita firmware", "PS Vita 펌웨어에서 {0} 복호화 중" },
    { "Decrypting: {}", "복호화 중: {0}" },
    { "Installing: {}", "설치 중: {0}" },
    { "Copying: {}", "복사 중: {0}" },
    { "Applying update: {}", "업데이트 적용 중: {0}" },
    { "Unpacking: {}", "압축 푸는 중: {0}" },
    { "Archive: {}", "압축 파일: {0}" },
    { "Firmware: {}", "펌웨어: {0}" },
    { "License: {}", "라이선스: {0}" },

    // results
    { "OK", "완료" },
    { "OK: {}", "완료: {0}" },
    { "OK (license saved; install PS Vita firmware to unlock Welcome Park)", "완료 (라이선스를 저장했습니다. Welcome Park를 쓰려면 PS Vita 펌웨어를 설치하세요)" },
    { "OK ({})", "완료 ({0})" },
    { "FAILED", "실패" },
    { "FAILED (see the log)", "실패 (로그를 확인하세요)" },
    { "FAILED (invalid license or storage error)", "실패 (라이선스가 올바르지 않거나 저장 장치 오류)" },
    { "FAILED (decryption or extraction error - see the log)", "실패 (복호화 또는 압축 풀기 오류 - 로그를 확인하세요)" },
    { "FAILED (not a readable .vpk/.zip/.vci)", "실패 (읽을 수 있는 .vpk/.zip/.vci가 아님)" },
    { "FAILED: sce_sys/param.sfo is unreadable", "실패: sce_sys/param.sfo를 읽을 수 없습니다" },
    { "FAILED: invalid installation path in sce_sys/param.sfo", "실패: sce_sys/param.sfo의 설치 경로가 올바르지 않습니다" },
    { "FAILED: source folder overlaps the installation destination", "실패: 원본 폴더가 설치 위치와 겹칩니다" },
    { "FAILED: NoNpDrm decryption failed - see the log", "실패: NoNpDrm 복호화에 실패했습니다 - 로그를 확인하세요" },
    { "FAILED: encrypted dump without sce_sys/package/work.bin", "실패: 암호화된 덤프에 sce_sys/package/work.bin이 없습니다" },
    { "FAILED: could not copy the folder - see the log", "실패: 폴더를 복사하지 못했습니다 - 로그를 확인하세요" },
    { "FAILED: install the base game before its update", "실패: 업데이트보다 본편 게임을 먼저 설치하세요" },
    { "FAILED: no license available to decrypt this content", "실패: 이 콘텐츠를 복호화할 라이선스가 없습니다" },
    { "FAILED: installed content metadata is missing", "실패: 설치된 콘텐츠의 메타데이터가 없습니다" },
    { "FAILED: it holds no Vita content. A game .zip must contain the app folder, a .pkg, or a .vpk.",
        "실패: Vita 콘텐츠가 없습니다. 게임 .zip에는 앱 폴더, .pkg 또는 .vpk가 들어 있어야 합니다." },
    { "FAILED: it holds only {}. A game .zip must contain the app folder, a .pkg, or a .vpk.",
        "실패: {0} 파일만 들어 있습니다. 게임 .zip에는 앱 폴더, .pkg 또는 .vpk가 들어 있어야 합니다." },
    { "FAILED: {} did not land in ux0/app/{}", "실패: {0} - ux0/app/{1}에 설치되지 않았습니다" },
    { "FAILED: {} - install the game before its update", "실패: {0} - 업데이트보다 게임을 먼저 설치하세요" },
    { "FAILED: could not decrypt Welcome Park with this license", "실패: 이 라이선스로 Welcome Park를 복호화하지 못했습니다" },
    { "FAILED: cannot write {}", "실패: {0}에 쓸 수 없습니다" },
    { "FAILED: could not unpack {}", "실패: {0}의 압축을 풀지 못했습니다" },
    { "SKIPPED: kept the installed copy", "건너뜀: 설치된 항목을 그대로 두었습니다" },
    { "SKIPPED: no licence. Enter its zRIF in the launcher, or put the work.bin next to the archive.",
        "건너뜀: 라이선스가 없습니다. 런처에서 zRIF를 입력하거나 압축 파일 옆에 work.bin을 두세요." },
    { "SKIPPED: no license. Put the game's work.bin next to the .pkg, or enter its zRIF in the launcher.",
        "건너뜀: 라이선스가 없습니다. .pkg 옆에 게임의 work.bin을 두거나 런처에서 zRIF를 입력하세요." },
    { "SKIPPED: base game installation failed for {}", "건너뜀: {0}의 본편 게임 설치에 실패했습니다" },
    { "SKIPPED: install {} before its update.", "건너뜀: 업데이트보다 {0}을(를) 먼저 설치하세요." },
    { "Nothing to do: {} is already installed", "할 일 없음: {0} - 이미 설치되어 있습니다" },

    // notes
    { "AES self-test failed. Package installation was stopped to avoid writing corrupt data.",
        "AES 자체 검사에 실패했습니다. 손상된 데이터가 기록되지 않도록 패키지 설치를 중단했습니다." },
    { "Ignoring the staged zRIF: it is not a valid license key.", "입력한 zRIF는 올바른 라이선스 키가 아니어서 무시합니다." },
    { "Nothing to install. Put files in {} :", "설치할 항목이 없습니다. {0} 폴더에 파일을 넣으세요." },
    { "The 7z archive contains no Vita game folders, packages or licenses",
        "7z 압축 파일에 Vita 게임 폴더, 패키지, 라이선스가 없습니다" },
    { "Cannot access {}: {}", "{0}에 접근할 수 없습니다: {1}" },
    { "Scan failed: {}", "확인 실패: {0}", true },
    { "Deleted {} source file(s).", "원본 파일 {0}개를 삭제했습니다." },
    { "Kept source files.", "원본 파일을 그대로 두었습니다." },

    // questions and their answers
    { "{} holds a .pkg but no licence, and none was found next to it. Unpacking takes several minutes and will fail without one.",
        "{0}에는 .pkg가 있지만 라이선스가 없고, 옆에서도 찾지 못했습니다. 압축 풀기는 몇 분이 걸리며 라이선스가 없으면 실패합니다." },
    { "Delete {} source file(s) ({}) to free space?", "원본 파일 {0}개({1})를 삭제해 공간을 확보할까요?" },
    { "{} ({}) is already installed.", "{0} ({1}) - 이미 설치되어 있습니다." },
    { "Reinstall it", "다시 설치" },
    { "Keep the installed copy", "설치된 항목 유지" },
    { "Unpack anyway", "그래도 압축 풀기" },
    { "Skip and enter a zRIF first", "건너뛰고 zRIF부터 입력" },
    { "Delete and free space", "삭제하고 공간 확보" },
    { "Keep the files", "파일 유지" },

    // the last screen
    { "Nothing to install.", "설치할 항목이 없습니다." },
    { "Failed. Nothing was installed - see the log.", "실패했습니다. 설치된 항목이 없습니다 - 로그를 확인하세요." },
    { "Folder scan failed. Nothing was installed.", "폴더를 확인하지 못했습니다. 설치된 항목이 없습니다." },
    { "No Vita content found in the selected folder.", "선택한 폴더에 Vita 콘텐츠가 없습니다." },
    { "The selected file or folder is unavailable.", "선택한 파일이나 폴더를 사용할 수 없습니다." },
    { "Done. {} installed, {} skipped, {} failed.", "완료. 설치 {0}개, 건너뜀 {1}개, 실패 {2}개." },
    { "Done. {} installed, {} not.", "완료. {0}개 설치, {1}개 실패." },
    { "Done. {} item installed.", "완료. {0}개를 설치했습니다." },
    { "Done. {} items installed.", "완료. {0}개를 설치했습니다." },

    // any other failure: the word, then its reason, translated if it is one of the above
    { "FAILED: {}", "실패: {0}", true },
    { "ERROR: {}", "오류: {0}", true },
    { "SKIPPED: {}", "건너뜀: {0}", true },
};

bool g_korean = false;

bool starts_with(std::string_view text, std::string_view prefix) {
    return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
}

bool ends_with(std::string_view text, std::string_view suffix) {
    return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Fits a message to the pattern of a rule. The values that stand where the pattern has "{}" come back in
// `values`. A value takes as little of the message as it can, except the last one, which takes the rest.
bool fits(std::string_view pattern, std::string_view message, std::vector<std::string_view> &values) {
    values.clear();
    size_t at = pattern.find("{}");
    if (at == std::string_view::npos)
        return pattern == message;

    if (!starts_with(message, pattern.substr(0, at)))
        return false;
    size_t position = at;
    pattern.remove_prefix(at + 2);
    for (;;) {
        at = pattern.find("{}");
        if (at == std::string_view::npos) {
            // the text after the last value ends the message
            if (message.size() < position + pattern.size() || !ends_with(message, pattern))
                return false;
            values.push_back(message.substr(position, message.size() - pattern.size() - position));
            return true;
        }
        const std::string_view between = pattern.substr(0, at);
        const size_t found = message.find(between, position);
        if (between.empty() || found == std::string_view::npos)
            return false;
        values.push_back(message.substr(position, found - position));
        position = found + between.size();
        pattern.remove_prefix(at + 2);
    }
}

std::string localize_korean(std::string_view message);

// The Korean of a rule with the values of the message in it
std::string fill_in(const Rule &rule, const std::vector<std::string_view> &values) {
    std::string out;
    for (const char *c = rule.korean; *c; c++) {
        if (c[0] == '{' && c[1] >= '0' && c[1] <= '9' && c[2] == '}') {
            const size_t index = static_cast<size_t>(c[1] - '0');
            if (index < values.size())
                out += rule.inner ? localize_korean(values[index]) : std::string(values[index]);
            c += 2;
        } else {
            out += *c;
        }
    }
    return out;
}

std::string localize_korean(std::string_view message) {
    // The last screen can end with how many items still lack a license: "<summary> 2 need their own ..."
    for (const std::string_view tail : { std::string_view(" needs its own work.bin or zRIF."), std::string_view(" need their own work.bin or zRIF.") }) {
        if (!ends_with(message, tail))
            continue;
        const std::string_view head = message.substr(0, message.size() - tail.size());
        const size_t space = head.rfind(' ');
        if (space == std::string_view::npos)
            break;
        return localize_korean(head.substr(0, space)) + " " + std::string(head.substr(space + 1))
            + "개는 work.bin 또는 zRIF가 따로 필요합니다.";
    }

    std::vector<std::string_view> values;
    for (const Rule &rule : k_korean) {
        if (fits(rule.message, message, values))
            return fill_in(rule, values);
    }
    return std::string(message);
}

// ---------------------------------------------------------------------------
// Fonts
// ---------------------------------------------------------------------------

struct Face {
    stbtt_fontinfo info{};
    bool ok = false;
};

struct Glyph {
    int width = 0;
    int height = 0;
    int left = 0; // from the pen position to the left edge
    int top = 0; // from the baseline up to the top edge, negative above the baseline
    float advance = 0.f;
    std::vector<uint8_t> coverage;
};

Face g_standard, g_korean_face;
std::unordered_map<uint64_t, Glyph> g_glyphs;

bool open_face(Face &face, const uint8_t *data, size_t size) {
    face = {};
    if (!data || size < 12)
        return false;
    const int offset = stbtt_GetFontOffsetForIndex(data, 0);
    if (offset < 0 || !stbtt_InitFont(&face.info, data, offset))
        return false;
    face.ok = true;
    return true;
}

// The next character of UTF-8 text. Bytes that are not UTF-8 come back one by one.
char32_t next_character(std::string_view text, size_t &position) {
    const auto byte = [&](size_t index) { return static_cast<unsigned char>(text[index]); };
    const unsigned char lead = byte(position);
    size_t length = lead < 0x80 ? 1 : (lead & 0xE0) == 0xC0 ? 2 : (lead & 0xF0) == 0xE0 ? 3 : (lead & 0xF8) == 0xF0 ? 4 : 1;
    if (position + length > text.size())
        length = 1;
    for (size_t index = 1; index < length; index++) {
        if ((byte(position + index) & 0xC0) != 0x80) {
            length = 1;
            break;
        }
    }
    char32_t code = lead;
    if (length == 2)
        code = lead & 0x1F;
    else if (length == 3)
        code = lead & 0x0F;
    else if (length == 4)
        code = lead & 0x07;
    for (size_t index = 1; index < length; index++)
        code = (code << 6) | (byte(position + index) & 0x3F);
    position += length;
    return code;
}

// The glyph of a character at a size: from the standard font when it has the character, from the Korean
// font when only that one has it.
const Glyph &glyph_for(char32_t code, int size) {
    const uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(size)) << 32) | code;
    const auto found = g_glyphs.find(key);
    if (found != g_glyphs.end())
        return found->second;

    const Face *face = &g_standard;
    int index = stbtt_FindGlyphIndex(&g_standard.info, static_cast<int>(code));
    if (index == 0 && g_korean_face.ok) {
        const int korean_index = stbtt_FindGlyphIndex(&g_korean_face.info, static_cast<int>(code));
        if (korean_index != 0) {
            face = &g_korean_face;
            index = korean_index;
        }
    }

    Glyph glyph;
    const float scale = stbtt_ScaleForMappingEmToPixels(&face->info, static_cast<float>(size));
    int advance = 0, bearing = 0;
    stbtt_GetGlyphHMetrics(&face->info, index, &advance, &bearing);
    glyph.advance = advance * scale;
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    stbtt_GetGlyphBitmapBox(&face->info, index, scale, scale, &x0, &y0, &x1, &y1);
    if (x1 > x0 && y1 > y0) {
        glyph.width = x1 - x0;
        glyph.height = y1 - y0;
        glyph.left = x0;
        glyph.top = y0;
        glyph.coverage.resize(static_cast<size_t>(glyph.width) * glyph.height);
        stbtt_MakeGlyphBitmap(&face->info, glyph.coverage.data(), glyph.width, glyph.height, glyph.width, scale, scale, index);
    }
    return g_glyphs.emplace(key, std::move(glyph)).first->second;
}

// Where the baseline of a line lies under its top, and how far apart lines are. Both follow the standard
// font, so that a line with Hangul in it sits like one without.
int ascent(int size) {
    int up = 0, down = 0, gap = 0;
    stbtt_GetFontVMetrics(&g_standard.info, &up, &down, &gap);
    return static_cast<int>(std::lround(up * stbtt_ScaleForMappingEmToPixels(&g_standard.info, static_cast<float>(size))));
}

int line_height(int size) {
    int up = 0, down = 0, gap = 0;
    stbtt_GetFontVMetrics(&g_standard.info, &up, &down, &gap);
    const float scale = stbtt_ScaleForMappingEmToPixels(&g_standard.info, static_cast<float>(size));
    return std::max(size + 4, static_cast<int>(std::lround((up - down + gap) * scale)));
}

} // namespace

void set_language(const std::string &language) {
    g_korean = language == "ko";
}

bool translated() {
    return g_korean;
}

std::string localize(const std::string &message) {
    return g_korean ? localize_korean(message) : message;
}

bool set_fonts(const uint8_t *standard, size_t standard_size, const uint8_t *korean, size_t korean_size) {
    clear_fonts();
    // Both or none: with one of them missing a part of the text could not be drawn
    if (!open_face(g_standard, standard, standard_size) || !open_face(g_korean_face, korean, korean_size)) {
        clear_fonts();
        return false;
    }
    return true;
}

void clear_fonts() {
    g_standard = {};
    g_korean_face = {};
    g_glyphs.clear();
}

bool has_fonts() {
    return g_standard.ok;
}

int text_width(const std::string &text, int size) {
    if (!g_standard.ok)
        return 0;
    float width = 0.f;
    for (size_t position = 0; position < text.size();)
        width += glyph_for(next_character(text, position), size).advance;
    return static_cast<int>(std::ceil(width));
}

void draw_text(const Frame &frame, int x, int y, const std::string &text, uint32_t rgba, int size) {
    if (!g_standard.ok || !frame.pixels)
        return;
    const uint8_t colour[3] = { static_cast<uint8_t>(rgba >> 24), static_cast<uint8_t>(rgba >> 16), static_cast<uint8_t>(rgba >> 8) };
    const int baseline = y + ascent(size);
    float pen = static_cast<float>(x);
    for (size_t position = 0; position < text.size();) {
        const Glyph &glyph = glyph_for(next_character(text, position), size);
        const int left = static_cast<int>(std::lround(pen)) + glyph.left;
        const int top = baseline + glyph.top;
        for (int row = 0; row < glyph.height; row++) {
            const int py = top + row;
            if (py < 0 || py >= frame.height)
                continue;
            uint8_t *line = frame.pixels + static_cast<size_t>(py) * frame.stride;
            for (int column = 0; column < glyph.width; column++) {
                const int px = left + column;
                const unsigned cover = glyph.coverage[static_cast<size_t>(row) * glyph.width + column];
                if (px < 0 || px >= frame.width || cover == 0)
                    continue;
                uint8_t *pixel = line + static_cast<size_t>(px) * 4;
                for (int channel = 0; channel < 3; channel++)
                    pixel[channel] = static_cast<uint8_t>((pixel[channel] * (255 - cover) + colour[channel] * cover + 127) / 255);
                pixel[3] = 0xff;
            }
        }
        pen += glyph.advance;
    }
}

void draw_text_centered(const Frame &frame, int y, const std::string &text, uint32_t rgba, int size) {
    draw_text(frame, std::max(8, (frame.width - text_width(text, size)) / 2), y, text, rgba, size);
}

std::vector<std::string> wrap(const std::string &text, int size, int max_width, size_t max_lines) {
    std::vector<std::string> lines;
    if (max_lines == 0 || max_width <= 0)
        return lines;

    bool cut = false;
    std::string line;
    const auto finish_line = [&]() {
        if (lines.size() < max_lines)
            lines.push_back(line);
        else
            cut = true;
        line.clear();
    };
    // How many bytes of a word fit in a width: whole characters, and at least one
    const auto fitting = [&](const std::string &word, const std::string &before) {
        size_t take = 0;
        for (size_t next = 0; next < word.size();) {
            next_character(word, next);
            if (take && text_width(before + word.substr(0, next), size) > max_width)
                break;
            take = next;
        }
        return take;
    };

    for (size_t position = 0; position < text.size() && !cut;) {
        const size_t start = text.find_first_not_of(' ', position);
        if (start == std::string::npos)
            break;
        size_t end = text.find(' ', start);
        if (end == std::string::npos)
            end = text.size();
        position = end;
        std::string word = text.substr(start, end - start);

        if (!line.empty() && text_width(line + " " + word, size) <= max_width) {
            line += " " + word;
            continue;
        }
        if (!line.empty()) {
            // A word that needs a line of its own and more goes on after a short line instead of
            // leaving that line nearly empty
            if (text_width(word, size) > max_width && text_width(line, size) < max_width / 3) {
                const size_t take = fitting(word, line + " ");
                line += " " + word.substr(0, take);
                word.erase(0, take);
            }
            finish_line();
        }
        // a word wider than a line is cut where the line is full
        while (text_width(word, size) > max_width) {
            const size_t take = fitting(word, std::string());
            line = word.substr(0, take);
            finish_line();
            word.erase(0, take);
        }
        line = word;
    }
    if (!line.empty())
        finish_line();

    if (cut && !lines.empty()) {
        // room for the dots at the end of the last line
        std::string &last = lines.back();
        while (!last.empty() && text_width(last + "...", size) > max_width) {
            size_t remove = last.size() - 1;
            while (remove > 0 && (static_cast<unsigned char>(last[remove]) & 0xC0) == 0x80)
                remove--;
            last.erase(remove);
        }
        last += "...";
    }
    return lines;
}

int draw_block_centered(const Frame &frame, int centre_y, const std::string &text, uint32_t rgba, int size, size_t max_lines) {
    constexpr int margin = 48;
    if (!g_standard.ok)
        return 0;
    const std::vector<std::string> lines = wrap(text, size, frame.width - 2 * margin, max_lines);
    if (lines.empty())
        return 0;
    const int step = line_height(size);
    const int height = static_cast<int>(lines.size()) * step;
    int y = centre_y - height / 2;
    for (const std::string &line : lines) {
        draw_text_centered(frame, y, line, rgba, size);
        y += step;
    }
    return height;
}

} // namespace installer_text
