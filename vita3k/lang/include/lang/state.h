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

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace lang {

// Translatable string keys defined in lang/strings.def.
enum class str : uint16_t {
#define LANG_STRING(name, key) name,
#include <lang/strings.def>
#undef LANG_STRING

    _count
};

// Get a translated string. Returns English default if no translation set.
const std::string &get(str key);

// Select a catalog by locale tag or Vita sys_lang enum value.
bool set_locale(std::string_view locale_tag);
bool set_locale(int sys_lang);

// Reset all strings to English defaults.
void reset_defaults();

// The same string in the language of the frontend instead of the Vita system language. For the emulator's own
// screens (the Switch quick menu, the shader notice), which the game's language should not change.
// Until set_ui_locale() is called it is the same as get().
const std::string &ui(str key);

// Select the catalog of the frontend language. An unknown or empty tag selects English and returns false.
bool set_ui_locale(std::string_view locale_tag);

// Every Hangul syllable in the strings of a catalog, sorted. The overlay gives them a font page of their own
// (overlay::fontmgr::set_compact_glyphs).
std::vector<char32_t> hangul_syllables(std::string_view locale_tag);

} // namespace lang
