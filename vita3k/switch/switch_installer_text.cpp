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

#include <string_view>
#include <vector>

namespace installer_text {

namespace {

// A text of the installer and its Korean. "{}" in the text stands for a name that the installer puts there and
// "{#}" for a number; "{0}", "{1}" in the Korean are those values, in the order of the text.
struct Rule {
    const char *message;
    const char *korean;
};

// Listed from the particular to the general: the first rule that fits a text is used.
constexpr Rule k_korean[] = {
    // the screen (installer_ui.cpp)
    { "Installer", "설치" },
    { "Select", "선택" },
    { "Continue ({#})", "계속 ({0})" },
    { "Continue", "계속" },
    { "Elapsed time {}", "경과 시간 {0}" },
    { "Leave the console on until the installation is finished.", "설치가 끝날 때까지 본체를 켜 두세요." },
    { "Nothing was installed.", "설치된 항목이 없습니다." },
    { "What is finished will be listed here.", "완료된 항목이 여기에 표시됩니다." },

    // what it is doing
    { "Looking for content", "콘텐츠 찾는 중" },
    { "Unpacking", "압축 푸는 중" },
    { "Cleaning up", "정리 중" },
    { "Installing firmware", "펌웨어 설치 중" },
    { "Adding license", "라이선스 추가 중" },
    { "Installing package", "패키지 설치 중" },
    { "Installing archive", "압축 파일 설치 중" },
    { "Installing folder", "폴더 설치 중" },
    { "Decrypting", "복호화 중" },
    { "Copying", "복사 중" },
    { "Installing", "설치 중" },
    { "Applying update", "업데이트 적용 중" },

    // questions
    { "Already installed", "이미 설치됨" },
    { "{} ({}) is already installed. Install it again?", "{0} ({1})은(는) 이미 설치되어 있습니다. 다시 설치할까요?" },
    { "Reinstall", "다시 설치" },
    { "Keep it", "그대로 두기" },
    { "No license found", "라이선스 없음" },
    { "{} holds a package without a license, and there is none next to it. Unpacking takes several minutes, and the package cannot be installed without one.",
        "{0}에 라이선스가 없는 패키지가 들어 있고, 옆에도 라이선스가 없습니다. 압축을 푸는 데 몇 분이 걸리며, 라이선스가 없으면 패키지를 설치할 수 없습니다." },
    { "Unpack anyway", "그래도 압축 풀기" },
    { "Skip it", "건너뛰기" },
    { "Delete the installation file", "설치 파일 삭제" },
    { "Delete the installation files", "설치 파일 삭제" },
    { "The installed file is not needed anymore and takes {} on the SD card. Delete it?",
        "설치를 마친 파일은 더 이상 필요하지 않으며 SD 카드에서 {0}를 차지합니다. 삭제할까요?" },
    { "The {#} installed files are not needed anymore and take {} on the SD card. Delete them?",
        "설치를 마친 파일 {0}개는 더 이상 필요하지 않으며 SD 카드에서 {1}를 차지합니다. 삭제할까요?" },
    { "Delete", "삭제" },
    { "Keep", "남겨 두기" },

    // the end
    { "Finished with problems", "완료 (일부 문제 있음)" },
    { "Finished", "완료" },
    { "Nothing was installed", "설치된 항목 없음" },
    { "Nothing to install", "설치할 항목 없음" },
    { "The folder could not be read", "폴더를 읽지 못했습니다" },
    { "The installer cannot run", "설치 프로그램을 실행할 수 없습니다" },
    { "There is no Vita content in the selected folder.", "선택한 폴더에 Vita 콘텐츠가 없습니다." },
    { "The selected file or folder is not there anymore.", "선택한 파일이나 폴더가 더 이상 없습니다." },
    { "Its decryption test failed. Nothing was installed, so that no damaged data is written.",
        "복호화 자체 검사에 실패했습니다. 손상된 데이터가 기록되지 않도록 아무것도 설치하지 않았습니다." },
    { "Put firmware (.pup), packages (.pkg) with their work.bin, or archives (.vpk, .zip, .7z, .vci) into {}.",
        "펌웨어(.pup), work.bin이 함께 있는 패키지(.pkg), 압축 파일(.vpk, .zip, .7z, .vci)을 {0}에 넣으세요." },
    { "One of them needs its own work.bin or zRIF.", "그중 1개는 work.bin 또는 zRIF가 따로 필요합니다." },
    { "{#} of them need their own work.bin or zRIF.", "그중 {0}개는 work.bin 또는 zRIF가 따로 필요합니다." },

    // what became of a file: done
    { "License for Welcome Park. Install the PS Vita firmware to unlock it.", "Welcome Park 라이선스. PS Vita 펌웨어를 설치하면 사용할 수 있습니다." },
    { "License for {}", "{0} 라이선스" },
    { "License", "라이선스" },
    { "Firmware {}", "펌웨어 {0}" },
    { "From the firmware", "펌웨어에서 가져옴" },
    { "Update for {}", "{0} 업데이트" },
    { "Add-on content for {}", "{0} 추가 콘텐츠" },
    { "Theme for {}", "{0} 테마" },
    { "Update", "업데이트" },
    { "Add-on content", "추가 콘텐츠" },
    { "Theme", "테마" },
    { "The installed copy was kept.", "설치되어 있던 것을 그대로 두었습니다." },

    // skipped
    { "It has no license. Enter its zRIF in the launcher, or put its work.bin next to the archive.",
        "라이선스가 없습니다. 런처에서 zRIF를 입력하거나 work.bin을 압축 파일 옆에 두세요." },
    { "It has no license. Put the game's work.bin next to the .pkg, or enter its zRIF in the launcher.",
        "라이선스가 없습니다. 게임의 work.bin을 .pkg 옆에 두거나 런처에서 zRIF를 입력하세요." },
    { "It is not a valid license key.", "올바른 라이선스 키가 아닙니다." },
    { "Install the game before its update.", "업데이트보다 게임을 먼저 설치하세요." },
    { "Install {} before its update.", "업데이트보다 {0}을(를) 먼저 설치하세요." },
    { "Its game {} could not be installed.", "게임 본편({0})을 설치하지 못했습니다." },

    // failed
    { "Its sce_sys/param.sfo cannot be read.", "sce_sys/param.sfo를 읽을 수 없습니다." },
    { "Its sce_sys/param.sfo names an invalid folder.", "sce_sys/param.sfo에 적힌 폴더 이름이 올바르지 않습니다." },
    { "The folder is inside the one it would be installed to.", "이 폴더는 설치될 위치 안에 들어 있습니다." },
    { "NoNpDrm decryption failed. The log has the details.", "NoNpDrm 복호화에 실패했습니다. 자세한 내용은 로그에 있습니다." },
    { "The dump is encrypted and has no sce_sys/package/work.bin.", "덤프가 암호화되어 있는데 sce_sys/package/work.bin이 없습니다." },
    { "The folder could not be copied. The log has the details.", "폴더를 복사하지 못했습니다. 자세한 내용은 로그에 있습니다." },
    { "There is no license to decrypt it with.", "복호화에 쓸 라이선스가 없습니다." },
    { "Its content could not be decrypted or written. The log has the details.", "내용을 복호화하거나 기록하지 못했습니다. 자세한 내용은 로그에 있습니다." },
    { "The log has the details.", "자세한 내용은 로그에 있습니다." },
    { "It did not arrive in ux0/app/{}.", "ux0/app/{0}에 설치되지 않았습니다." },
    { "It could not be written to the SD card.", "SD 카드에 쓰지 못했습니다." },
    { "It could not be unpacked. The archive may be damaged, or the SD card full.",
        "압축을 풀지 못했습니다. 압축 파일이 손상되었거나 SD 카드가 가득 찼을 수 있습니다." },
    { "It could not be decrypted with this license.", "이 라이선스로 복호화하지 못했습니다." },
    { "The file is not a PS Vita firmware, or it is damaged.", "PS Vita 펌웨어 파일이 아니거나 손상되었습니다." },
    { "The license is invalid, or could not be saved.", "라이선스가 올바르지 않거나 저장하지 못했습니다." },
    { "It is not a readable .vpk, .zip or .vci.", "읽을 수 있는 .vpk, .zip, .vci 파일이 아닙니다." },
    { "It holds no Vita content. A game's .zip has to contain its folder, a .pkg or a .vpk.",
        "Vita 콘텐츠가 들어 있지 않습니다. 게임 .zip에는 게임 폴더나 .pkg, .vpk가 들어 있어야 합니다." },
    { "It holds only {}. A game's .zip has to contain its folder, a .pkg or a .vpk.",
        "{0} 파일만 들어 있습니다. 게임 .zip에는 게임 폴더나 .pkg, .vpk가 들어 있어야 합니다." },
    { "The 7z archive contains no Vita game folders, packages or licenses", "7z 압축 파일에 Vita 게임 폴더, 패키지, 라이선스가 없습니다" },
    { "Cannot read {}", "{0}을(를) 읽을 수 없습니다" },

    // how many installation files were deleted, and "3 of 12"
    { "{#} deleted", "{0}개 삭제됨" },
    { "{#} of {#}", "{0} / {1}" },
};

// What stands where the name of a file does
constexpr Rule k_korean_names[] = {
    { "Unpacked files", "압축을 푼 파일" },
    { "The entered zRIF", "입력한 zRIF" },
    { "Installation files", "설치 파일" },
};

// The parts of the line that ends an installation: "2 items installed, 1 item skipped, 1 item not installed."
constexpr Rule k_korean_counts[] = {
    { "{#} item installed", "{0}개 설치됨" },
    { "{#} items installed", "{0}개 설치됨" },
    { "{#} item skipped", "{0}개 건너뜀" },
    { "{#} items skipped", "{0}개 건너뜀" },
    { "{#} item not installed", "{0}개 설치 안 됨" },
    { "{#} items not installed", "{0}개 설치 안 됨" },
    { "Nothing was changed", "변경된 것이 없습니다" },
};

bool g_korean = false;

bool starts_with(std::string_view text, std::string_view prefix) {
    return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
}

bool ends_with(std::string_view text, std::string_view suffix) {
    return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// A place for a value in a pattern
struct Slot {
    size_t at;
    size_t length;
    bool number;
};

// The first place for a value in a pattern: "{}" for any text, "{#}" for a number
bool first_slot(std::string_view pattern, Slot &slot) {
    for (size_t at = pattern.find('{'); at != std::string_view::npos; at = pattern.find('{', at + 1)) {
        if (pattern.compare(at, 2, "{}") == 0) {
            slot = { at, 2, false };
            return true;
        }
        if (pattern.compare(at, 3, "{#}") == 0) {
            slot = { at, 3, true };
            return true;
        }
    }
    return false;
}

bool is_number(std::string_view text) {
    if (text.empty())
        return false;
    for (const char c : text) {
        if (c < '0' || c > '9')
            return false;
    }
    return true;
}

// Fits a text to the pattern of a rule. The values that stand where the pattern has "{}" or "{#}" come back
// in `values`. A value takes as little of the text as it can, except the last one, which takes the rest.
bool fits(std::string_view pattern, std::string_view message, std::vector<std::string_view> &values) {
    values.clear();
    Slot slot;
    if (!first_slot(pattern, slot))
        return pattern == message;

    if (!starts_with(message, pattern.substr(0, slot.at)))
        return false;
    size_t position = slot.at;
    for (;;) {
        const bool number = slot.number;
        pattern.remove_prefix(slot.at + slot.length);
        std::string_view value;
        if (!first_slot(pattern, slot)) {
            // the text after the last value ends the message
            if (message.size() < position + pattern.size() || !ends_with(message, pattern))
                return false;
            value = message.substr(position, message.size() - pattern.size() - position);
            if (number && !is_number(value))
                return false;
            values.push_back(value);
            return true;
        }
        const std::string_view between = pattern.substr(0, slot.at);
        const size_t found = message.find(between, position);
        if (between.empty() || found == std::string_view::npos)
            return false;
        value = message.substr(position, found - position);
        if (number && !is_number(value))
            return false;
        values.push_back(value);
        position = found + between.size();
    }
}

// The Korean of a rule with the values of the text in it
std::string fill_in(const Rule &rule, const std::vector<std::string_view> &values) {
    std::string out;
    for (const char *c = rule.korean; *c; c++) {
        if (c[0] == '{' && c[1] >= '0' && c[1] <= '9' && c[2] == '}') {
            const size_t index = static_cast<size_t>(c[1] - '0');
            if (index < values.size())
                out += values[index];
            c += 2;
        } else {
            out += *c;
        }
    }
    return out;
}

template <size_t Count>
bool translate(const Rule (&rules)[Count], std::string_view text, std::string &korean) {
    std::vector<std::string_view> values;
    for (const Rule &rule : rules) {
        if (fits(rule.message, text, values)) {
            korean = fill_in(rule, values);
            return true;
        }
    }
    return false;
}

// The line that ends an installation: counts with commas between them, a full stop, and sometimes advice
// after it. False when the text is not such a line.
bool translate_counts(std::string_view text, std::string &korean) {
    const size_t stop = text.find('.');
    if (stop == std::string_view::npos)
        return false;
    std::string_view counts = text.substr(0, stop), advice = text.substr(stop + 1);
    korean.clear();
    while (!counts.empty()) {
        const size_t comma = counts.find(", ");
        std::string part;
        if (!translate(k_korean_counts, counts.substr(0, comma), part))
            return false;
        korean += (korean.empty() ? "" : ", ") + part;
        counts.remove_prefix(comma == std::string_view::npos ? counts.size() : comma + 2);
    }
    if (korean.empty())
        return false;
    korean += '.';
    if (!advice.empty()) {
        if (advice.front() != ' ')
            return false;
        std::string advice_korean;
        advice.remove_prefix(1);
        korean += ' ';
        korean += translate(k_korean, advice, advice_korean) ? advice_korean : std::string(advice);
    }
    return true;
}

} // namespace

void set_language(const std::string &language) {
    g_korean = language == "ko";
}

bool translated() {
    return g_korean;
}

std::string localize(const std::string &text) {
    std::string korean;
    if (g_korean && (translate(k_korean, text, korean) || translate_counts(text, korean)))
        return korean;
    return text;
}

std::string localize_name(const std::string &name) {
    if (g_korean) {
        for (const Rule &rule : k_korean_names) {
            if (name == rule.message)
                return rule.korean;
        }
    }
    return name;
}

} // namespace installer_text
