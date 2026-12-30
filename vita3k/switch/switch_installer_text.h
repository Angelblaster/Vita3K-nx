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

#include <string>

// Text of the installer screen in the language of the launcher.
//
// The installer (switch_installer.cpp) and its screen (installer_ui.cpp) write their text in English, and it
// goes to the log as it is. The screen translates what it draws. This part has no libnx in it, so that it
// can be tested off the console.
namespace installer_text {

// The language the launcher runs in, as it gives it with --ui-language. Only "ko" has a translation.
void set_language(const std::string &language);
bool translated();

// A text of the installer or of its screen in that language. A text without a translation comes back as it
// is, and so does every name of a file or of a game inside a text.
std::string localize(const std::string &text);

// The same for what stands where the name of a file does ("Unpacked files", "The entered zRIF"): only a
// name that is exactly one of those is translated, so that no name of a file is taken for a message.
std::string localize_name(const std::string &name);

} // namespace installer_text
