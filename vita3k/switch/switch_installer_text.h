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

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Text of the installer screen in the language of the launcher.
//
// The install flow writes its messages in English, and they go to the log as they are. The screen translates
// a message when it draws it, and draws it with outline fonts, because the 8x8 font of the screen only has
// ASCII. This part has no libnx in it, so that it can be tested off the console.
namespace installer_text {

// The language the launcher runs in, as it gives it with --ui-language. Only "ko" has a translation.
void set_language(const std::string &language);
bool translated();

// A message of the install flow in that language. A message without a translation comes back as it is,
// and so does every name of a file or of a game inside a message.
std::string localize(const std::string &message);

// The fonts of the screen: the standard font of the console, and the one with Hangul for what the first
// lacks. The data has to stay valid until clear_fonts(). False, and no fonts, unless both can be read.
bool set_fonts(const uint8_t *standard, size_t standard_size, const uint8_t *korean, size_t korean_size);
void clear_fonts();
bool has_fonts();

// A frame of the screen: RGBA8888, `stride` bytes a row.
struct Frame {
    uint8_t *pixels = nullptr;
    uint32_t stride = 0;
    int width = 0;
    int height = 0;
};

// Width in pixels of one line of text at a font size given as its pixel height.
int text_width(const std::string &text, int size);

// Draws one line with its top at `y`. Colours are 0xRRGGBBAA.
void draw_text(const Frame &frame, int x, int y, const std::string &text, uint32_t rgba, int size);
void draw_text_centered(const Frame &frame, int y, const std::string &text, uint32_t rgba, int size);

// Breaks a text into lines no wider than `max_width`: at spaces where it can, inside a word where it must
// (the name of a package is one long word). What does not fit in `max_lines` ends in "...".
std::vector<std::string> wrap(const std::string &text, int size, int max_width, size_t max_lines);

// Draws a wrapped block centred vertically on `centre_y`. Returns its height.
int draw_block_centered(const Frame &frame, int centre_y, const std::string &text, uint32_t rgba, int size,
    size_t max_lines);

} // namespace installer_text
