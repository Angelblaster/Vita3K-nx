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

#include <lang/state.h>

#include "generated_catalog.h"

#include <algorithm>
#include <array>

namespace lang {

static std::array<std::string, static_cast<size_t>(str::_count)> g_strings;
// The strings of the frontend language. Not used before set_ui_locale().
static std::array<std::string, static_cast<size_t>(str::_count)> g_ui_strings;
static bool g_ui_locale_set = false;

namespace {

constexpr size_t k_string_count = static_cast<size_t>(str::_count);
static_assert(generated::k_string_count == k_string_count, "Generated lang catalog is out of sync with lang::str.");

void apply_locale(const generated::LocaleData &locale) {
    for (size_t index = 0; index < k_string_count; ++index)
        g_strings[index] = locale.strings[index];
}

void apply_ui_locale(const generated::LocaleData &locale) {
    for (size_t index = 0; index < k_string_count; ++index)
        g_ui_strings[index] = locale.strings[index];
}

std::string_view locale_tag_for_sys_lang(int sys_lang) {
    using namespace std::literals;

    static constexpr std::array locale_tags = {
        "ja"sv,
        "en"sv,
        "fr"sv,
        "es"sv,
        "de"sv,
        "it"sv,
        "nl"sv,
        "pt-PT"sv,
        "ru"sv,
        "ko"sv,
        "zh-Hant"sv,
        "zh-Hans"sv,
        "fi"sv,
        "sv"sv,
        "da"sv,
        "no"sv,
        "pl"sv,
        "pt-BR"sv,
        "en-GB"sv,
        "tr"sv,
    };

    const auto index = static_cast<size_t>(sys_lang);
    return index < locale_tags.size() ? locale_tags[index] : "en"sv;
}

struct DefaultInit {
    DefaultInit() { reset_defaults(); }
};
static DefaultInit s_init;

} // namespace

const std::string &get(str key) {
    return g_strings[static_cast<size_t>(key)];
}

bool set_locale(std::string_view locale_tag) {
    if (locale_tag.empty()) {
        reset_defaults();
        return true;
    }

    const auto *locale = generated::find_locale(locale_tag);
    if (!locale) {
        reset_defaults();
        return false;
    }

    apply_locale(*locale);
    return true;
}

bool set_locale(int sys_lang) {
    return set_locale(locale_tag_for_sys_lang(sys_lang));
}

void reset_defaults() {
    apply_locale(generated::english_locale());
}

const std::string &ui(str key) {
    // A build without a frontend language (the desktop ones) keeps following the Vita system language.
    return (g_ui_locale_set ? g_ui_strings : g_strings)[static_cast<size_t>(key)];
}

bool set_ui_locale(std::string_view locale_tag) {
    // The Switch launcher has one Portuguese, the one of Portugal.
    if (locale_tag == "pt")
        locale_tag = "pt-PT";
    const auto *locale = locale_tag.empty() ? nullptr : generated::find_locale(locale_tag);
    apply_ui_locale(locale ? *locale : generated::english_locale());
    g_ui_locale_set = true;
    return locale != nullptr;
}

std::vector<char32_t> hangul_syllables(std::string_view locale_tag) {
    std::vector<char32_t> syllables;
    const auto *locale = generated::find_locale(locale_tag);
    if (!locale)
        return syllables;

    for (const std::string_view text : locale->strings) {
        // Hangul syllables (U+AC00..U+D7A3) are three bytes in UTF-8: 1110xxxx 10xxxxxx 10xxxxxx
        for (size_t index = 0; index + 2 < text.size(); ++index) {
            const auto first = static_cast<unsigned char>(text[index]);
            const auto second = static_cast<unsigned char>(text[index + 1]);
            const auto third = static_cast<unsigned char>(text[index + 2]);
            if ((first & 0xF0) != 0xE0 || (second & 0xC0) != 0x80 || (third & 0xC0) != 0x80)
                continue;
            const char32_t code = (static_cast<char32_t>(first & 0x0F) << 12)
                | (static_cast<char32_t>(second & 0x3F) << 6) | (third & 0x3F);
            if (code >= 0xAC00 && code <= 0xD7A3)
                syllables.push_back(code);
            index += 2;
        }
    }

    std::sort(syllables.begin(), syllables.end());
    syllables.erase(std::unique(syllables.begin(), syllables.end()), syllables.end());
    return syllables;
}

} // namespace lang
