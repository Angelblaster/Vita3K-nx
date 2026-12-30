// Host test of the text of the installer screen (vita3k/switch/switch_installer_text.cpp): every rule of its
// tables, the messages as switch_installer.cpp and installer_ui.cpp put them together, and what has to stay
// as it is.
//
//   test_installer_text
//
// The source is part of this file, so that the test reads the tables themselves.
#include "../../../vita3k/switch/switch_installer_text.cpp"

#include <cstdio>
#include <string>

using namespace installer_text;

static int failures = 0;

static void expect(const std::string &message, const std::string &korean) {
    const std::string got = localize(message);
    if (got != korean) {
        failures++;
        std::printf("FAIL: %s\n   got: %s\n  want: %s\n", message.c_str(), got.c_str(), korean.c_str());
    }
}

static void expect_name(const std::string &name, const std::string &korean) {
    const std::string got = localize_name(name);
    if (got != korean) {
        failures++;
        std::printf("FAIL (name): %s\n   got: %s\n  want: %s\n", name.c_str(), got.c_str(), korean.c_str());
    }
}

// A message as the installer would make it from the pattern of a rule, and the Korean it has to become.
// A name gets a text with spaces and the words of other rules in it, a number gets digits.
static void sample_of(const Rule &rule, std::string &message, std::string &korean) {
    static const char *const names[] = { "Tales of Hearts R (PCSB00296)", "2.4 GB" };
    static const char *const numbers[] = { "3", "12" };
    std::vector<std::string> values;
    message.clear();
    for (const char *c = rule.message; *c; c++) {
        if (c[0] == '{' && c[1] == '}') {
            values.push_back(names[values.size() % 2]);
            message += values.back();
            c += 1;
        } else if (c[0] == '{' && c[1] == '#' && c[2] == '}') {
            values.push_back(numbers[values.size() % 2]);
            message += values.back();
            c += 2;
        } else {
            message += *c;
        }
    }
    korean.clear();
    for (const char *c = rule.korean; *c; c++) {
        if (c[0] == '{' && c[1] >= '0' && c[1] <= '9' && c[2] == '}') {
            const size_t index = static_cast<size_t>(c[1] - '0');
            if (index >= values.size()) {
                failures++;
                std::printf("FAIL: the Korean of \"%s\" uses value %zu, the text has %zu\n", rule.message, index, values.size());
            } else {
                korean += values[index];
            }
            c += 2;
        } else {
            korean += *c;
        }
    }
}

int main() {
    // 1. Without a language, and in a language without a translation, nothing changes
    expect("Installing package", "Installing package");
    expect_name("Unpacked files", "Unpacked files");
    set_language("fr");
    expect("Finished", "Finished");
    if (translated()) {
        failures++;
        std::printf("FAIL: French counts as translated\n");
    }

    set_language("ko");
    if (!translated()) {
        failures++;
        std::printf("FAIL: Korean does not count as translated\n");
    }

    // 2. Every rule gives its own Korean: none is hidden by a rule before it, and none leaves its text as it is
    int rules = 0;
    for (const Rule &rule : k_korean) {
        std::string message, korean;
        sample_of(rule, message, korean);
        expect(message, korean);
        if (message == korean) {
            failures++;
            std::printf("FAIL: the rule for \"%s\" changes nothing\n", rule.message);
        }
        rules++;
    }
    for (const Rule &rule : k_korean_names) {
        expect_name(rule.message, rule.korean);
        rules++;
    }
    for (const Rule &rule : k_korean_counts) {
        std::string message, korean;
        sample_of(rule, message, korean);
        expect(message + ".", korean + ".");
        rules++;
    }

    // 3. The messages as the installer puts them together
    expect("Persona 4 Golden (PCSE00120) is already installed. Install it again?",
        "Persona 4 Golden (PCSE00120)은(는) 이미 설치되어 있습니다. 다시 설치할까요?");
    expect("game.zip holds a package without a license, and there is none next to it. Unpacking takes several minutes, and the package cannot be installed without one.",
        "game.zip에 라이선스가 없는 패키지가 들어 있고, 옆에도 라이선스가 없습니다. 압축을 푸는 데 몇 분이 걸리며, 라이선스가 없으면 패키지를 설치할 수 없습니다.");
    expect("The installed file is not needed anymore and takes 812 MB on the SD card. Delete it?",
        "설치를 마친 파일은 더 이상 필요하지 않으며 SD 카드에서 812 MB를 차지합니다. 삭제할까요?");
    expect("The 3 installed files are not needed anymore and take 2.4 GB on the SD card. Delete them?",
        "설치를 마친 파일 3개는 더 이상 필요하지 않으며 SD 카드에서 2.4 GB를 차지합니다. 삭제할까요?");
    expect("Put firmware (.pup), packages (.pkg) with their work.bin, or archives (.vpk, .zip, .7z, .vci) into sdmc:/switch/vita3k/install.",
        "펌웨어(.pup), work.bin이 함께 있는 패키지(.pkg), 압축 파일(.vpk, .zip, .7z, .vci)을 sdmc:/switch/vita3k/install에 넣으세요.");
    expect("It did not arrive in ux0/app/PCSE00120.", "ux0/app/PCSE00120에 설치되지 않았습니다.");
    expect("Its game PCSE00120 could not be installed.", "게임 본편(PCSE00120)을 설치하지 못했습니다.");
    expect("Install PCSE00120 before its update.", "업데이트보다 PCSE00120을(를) 먼저 설치하세요.");
    expect("It holds only readme.txt, cover.jpg. A game's .zip has to contain its folder, a .pkg or a .vpk.",
        "readme.txt, cover.jpg 파일만 들어 있습니다. 게임 .zip에는 게임 폴더나 .pkg, .vpk가 들어 있어야 합니다.");
    expect("Cannot read sdmc:/games/P4G/sce_sys/param.sfo", "sdmc:/games/P4G/sce_sys/param.sfo을(를) 읽을 수 없습니다");
    expect("Update for PCSE00120", "PCSE00120 업데이트");
    expect("Add-on content for PCSE00120", "PCSE00120 추가 콘텐츠");
    expect("Theme for PCSE00120", "PCSE00120 테마");
    expect("License for PCSE00120", "PCSE00120 라이선스");
    expect("Firmware 3.74", "펌웨어 3.74");
    expect("5 deleted", "5개 삭제됨");
    // the screen
    expect("Elapsed time 1:05", "경과 시간 1:05");
    expect("Elapsed time 1:02:33", "경과 시간 1:02:33");
    expect("3 of 12", "3 / 12");
    expect("Continue (5)", "계속 (5)");

    // 4. The line that ends an installation
    expect("1 item installed.", "1개 설치됨.");
    expect("2 items installed, 1 item skipped, 3 items not installed.", "2개 설치됨, 1개 건너뜀, 3개 설치 안 됨.");
    expect("1 item not installed.", "1개 설치 안 됨.");
    expect("Nothing was changed.", "변경된 것이 없습니다.");
    expect("2 items installed. One of them needs its own work.bin or zRIF.", "2개 설치됨. 그중 1개는 work.bin 또는 zRIF가 따로 필요합니다.");
    expect("4 items not installed. 3 of them need their own work.bin or zRIF.", "4개 설치 안 됨. 그중 3개는 work.bin 또는 zRIF가 따로 필요합니다.");
    // advice without a rule stays as it is after the translated counts
    expect("1 item installed. Check the log.", "1개 설치됨. Check the log.");

    // 5. What is no message stays: names of games and files, also where they look like one
    for (const char *text : { "Persona 4 Golden", "PCSE00120", "Tales of Hearts R", "Sword of the New World", "game deleted",
             "Continue (the sequel)", "many items installed.", "1 item installed", "" })
        expect(text, text);
    for (const char *name : { "Update", "License", "Installer", "Finished", "Persona 4 Golden.pkg", "Tales of Hearts R" })
        expect_name(name, name);

    if (failures) {
        std::printf("%d failure(s) in the text of the installer screen\n", failures);
        return 1;
    }
    std::printf("text of the installer screen: %d rules, no problems\n", rules);
    return 0;
}
