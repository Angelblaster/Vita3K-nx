// Host test of the text of the installer screen (vita3k/switch/switch_installer_text.cpp): the translation of
// every kind of message that switch_installer.cpp makes, wrapping, and drawing with two fonts.
//
//   test_installer_text <latin font> <korean font> [directory for pictures]
#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>

#include "switch_installer_text.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

static std::vector<uint8_t> read_file(const char *path) {
    std::ifstream file(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>() };
}

static int failures = 0;
static void expect(const std::string &message, const std::string &korean) {
    const std::string got = installer_text::localize(message);
    if (got != korean) {
        failures++;
        std::printf("FAIL: %s\n   got: %s\n  want: %s\n", message.c_str(), got.c_str(), korean.c_str());
    }
}

// --- the frame, as switch_installer.cpp lays it out --------------------------------------------------------
constexpr int kW = 1280, kH = 720;
static void fill(std::vector<uint8_t> &px, int x, int y, int w, int h, uint32_t rgba) {
    for (int j = std::max(0, y); j < std::min(kH, y + h); j++)
        for (int i = std::max(0, x); i < std::min(kW, x + w); i++) {
            uint8_t *p = &px[(static_cast<size_t>(j) * kW + i) * 4];
            p[0] = rgba >> 24; p[1] = rgba >> 16; p[2] = rgba >> 8; p[3] = rgba;
        }
}
static void write_ppm(const char *path, const std::vector<uint8_t> &px) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << kW << " " << kH << "\n255\n";
    for (size_t i = 0; i < px.size(); i += 4) out.write(reinterpret_cast<const char *>(&px[i]), 3);
}

int main(int argc, char **argv) {
    using namespace installer_text;
    if (argc < 3) {
        std::printf("usage: test_installer_text <latin font> <korean font> [directory for pictures]\n");
        return 2;
    }
    const std::string pictures = argc > 3 ? std::string(argv[3]) + "/" : std::string();

    // 1. Without a language nothing changes
    expect("Installing: Persona 4 Golden", "Installing: Persona 4 Golden");
    set_language("fr");
    expect("OK", "OK");
    if (translated()) { failures++; std::printf("FAIL: French counts as translated\n"); }

    // 2. Korean: every kind of message of switch_installer.cpp
    set_language("ko");
    expect("Vita3K - Installer", "Vita3K - 설치");
    expect("Folder: PCSG00563", "폴더: PCSG00563");
    expect("FAILED: sce_sys/param.sfo is unreadable", "실패: sce_sys/param.sfo를 읽을 수 없습니다");
    expect("FAILED: invalid installation path in sce_sys/param.sfo", "실패: sce_sys/param.sfo의 설치 경로가 올바르지 않습니다");
    expect("FAILED: source folder overlaps the installation destination", "실패: 원본 폴더가 설치 위치와 겹칩니다");
    expect("FAILED: NoNpDrm decryption failed - see the log", "실패: NoNpDrm 복호화에 실패했습니다 - 로그를 확인하세요");
    expect("FAILED: encrypted dump without sce_sys/package/work.bin", "실패: 암호화된 덤프에 sce_sys/package/work.bin이 없습니다");
    expect("Nothing to do: Persona 4 Golden is already installed", "할 일 없음: Persona 4 Golden - 이미 설치되어 있습니다");
    expect("Persona 4 Golden (PCSE00120) is already installed.", "Persona 4 Golden (PCSE00120) - 이미 설치되어 있습니다.");
    expect("Gravity Rush (EU) (PCSF00024) is already installed.", "Gravity Rush (EU) (PCSF00024) - 이미 설치되어 있습니다.");
    expect("Reinstall it", "다시 설치");
    expect("Keep the installed copy", "설치된 항목 유지");
    expect("SKIPPED: kept the installed copy", "건너뜀: 설치된 항목을 그대로 두었습니다");
    expect("Decrypting: Persona 4 Golden", "복호화 중: Persona 4 Golden");
    expect("Installing: Persona 4 Golden", "설치 중: Persona 4 Golden");
    expect("FAILED: could not copy the folder - see the log", "실패: 폴더를 복사하지 못했습니다 - 로그를 확인하세요");
    expect("FAILED: install the base game before its update", "실패: 업데이트보다 본편 게임을 먼저 설치하세요");
    expect("Decrypting: Persona 4 Golden [gp]", "복호화 중: Persona 4 Golden [gp]");
    expect("FAILED: no license available to decrypt this content", "실패: 이 콘텐츠를 복호화할 라이선스가 없습니다");
    expect("Copying: Some DLC [ac]", "복사 중: Some DLC [ac]");
    expect("Applying update: Persona 4 Golden", "업데이트 적용 중: Persona 4 Golden");
    expect("FAILED (see the log)", "실패 (로그를 확인하세요)");
    expect("ERROR: filesystem error: cannot copy: No space left on device", "오류: filesystem error: cannot copy: No space left on device");
    expect("FAILED: Persona 4 Golden did not land in ux0/app/PCSE00120", "실패: Persona 4 Golden - ux0/app/PCSE00120에 설치되지 않았습니다");
    expect("OK: Persona 4 Golden [gd]", "완료: Persona 4 Golden [gd]");
    expect("Scanning folders", "폴더 확인 중");
    expect("Folder scan failed. Nothing was installed.", "폴더를 확인하지 못했습니다. 설치된 항목이 없습니다.");
    expect("No Vita content found in the selected folder.", "선택한 폴더에 Vita 콘텐츠가 없습니다.");
    expect("SKIPPED: base game installation failed for PCSE00120", "건너뜀: PCSE00120의 본편 게임 설치에 실패했습니다");
    expect("Done. 3 installed, 1 skipped, 0 failed.", "완료. 설치 3개, 건너뜀 1개, 실패 0개.");
    expect("Unpacking: game.pkg", "압축 푸는 중: game.pkg");
    expect("FAILED: cannot write game.pkg", "실패: game.pkg에 쓸 수 없습니다");
    expect("FAILED: could not unpack game.pkg", "실패: game.pkg의 압축을 풀지 못했습니다");
    expect("Installer unavailable", "설치 기능을 사용할 수 없습니다");
    expect("AES self-test failed. Package installation was stopped to avoid writing corrupt data.",
        "AES 자체 검사에 실패했습니다. 손상된 데이터가 기록되지 않도록 패키지 설치를 중단했습니다.");
    expect("The selected file or folder is unavailable.", "선택한 파일이나 폴더를 사용할 수 없습니다.");
    expect("Cannot access sdmc:/switch/vita3k/install: No such file or directory", "sdmc:/switch/vita3k/install에 접근할 수 없습니다: No such file or directory");
    expect("Ignoring the staged zRIF: it is not a valid license key.", "입력한 zRIF는 올바른 라이선스 키가 아니어서 무시합니다.");
    expect("Scan failed: directory iterator cannot open directory", "확인 실패: directory iterator cannot open directory");
    expect("FAILED: The 7z archive contains no Vita game folders, packages or licenses", "실패: 7z 압축 파일에 Vita 게임 폴더, 패키지, 라이선스가 없습니다");
    expect("game.zip holds a .pkg but no licence, and none was found next to it. Unpacking takes several minutes and will fail without one.",
        "game.zip에는 .pkg가 있지만 라이선스가 없고, 옆에서도 찾지 못했습니다. 압축 풀기는 몇 분이 걸리며 라이선스가 없으면 실패합니다.");
    expect("Unpack anyway", "그래도 압축 풀기");
    expect("Skip and enter a zRIF first", "건너뛰고 zRIF부터 입력");
    expect("SKIPPED: no licence. Enter its zRIF in the launcher, or put the work.bin next to the archive.",
        "건너뜀: 라이선스가 없습니다. 런처에서 zRIF를 입력하거나 압축 파일 옆에 work.bin을 두세요.");
    expect("Archive: game.vpk", "압축 파일: game.vpk");
    expect("Nothing to install", "설치할 항목 없음");
    expect("Nothing to install. Put files in sdmc:/switch/vita3k/install :", "설치할 항목이 없습니다. sdmc:/switch/vita3k/install 폴더에 파일을 넣으세요.");
    expect("Firmware: PSP2UPDAT.PUP", "펌웨어: PSP2UPDAT.PUP");
    expect("FAILED", "실패");
    expect("OK (3.74)", "완료 (3.74)");
    // Welcome Park (1.5.2)
    expect("Decrypting Welcome Park from PS Vita firmware", "PS Vita 펌웨어에서 Welcome Park 복호화 중");
    expect("OK (license saved; install PS Vita firmware to unlock Welcome Park)",
        "완료 (라이선스를 저장했습니다. Welcome Park를 쓰려면 PS Vita 펌웨어를 설치하세요)");
    expect("FAILED: could not decrypt Welcome Park with this license", "실패: 이 라이선스로 Welcome Park를 복호화하지 못했습니다");
    expect("OK: Welcome Park", "완료: Welcome Park");
    expect("License: work.bin", "라이선스: work.bin");
    expect("OK", "완료");
    expect("FAILED (invalid license or storage error)", "실패 (라이선스가 올바르지 않거나 저장 장치 오류)");
    expect("Package: UP1004-PCSE00120_00-PERSONA4GOLDEN00.pkg (decrypting, please wait)",
        "패키지: UP1004-PCSE00120_00-PERSONA4GOLDEN00.pkg (복호화 중입니다. 잠시 기다려 주세요)");
    expect("SKIPPED: install PCSE00120 before its update.", "건너뜀: 업데이트보다 PCSE00120을(를) 먼저 설치하세요.");
    expect("SKIPPED: no license. Put the game's work.bin next to the .pkg, or enter its zRIF in the launcher.",
        "건너뜀: 라이선스가 없습니다. .pkg 옆에 게임의 work.bin을 두거나 런처에서 zRIF를 입력하세요.");
    expect("FAILED: installed content metadata is missing", "실패: 설치된 콘텐츠의 메타데이터가 없습니다");
    expect("OK: PCSE00120", "완료: PCSE00120");
    expect("FAILED (decryption or extraction error - see the log)", "실패 (복호화 또는 압축 풀기 오류 - 로그를 확인하세요)");
    expect("FAILED (not a readable .vpk/.zip/.vci)", "실패 (읽을 수 있는 .vpk/.zip/.vci가 아님)");
    expect("FAILED: it holds no Vita content. A game .zip must contain the app folder, a .pkg, or a .vpk.",
        "실패: Vita 콘텐츠가 없습니다. 게임 .zip에는 앱 폴더, .pkg 또는 .vpk가 들어 있어야 합니다.");
    expect("FAILED: it holds only .iso .txt. A game .zip must contain the app folder, a .pkg, or a .vpk.",
        "실패: .iso .txt 파일만 들어 있습니다. 게임 .zip에는 앱 폴더, .pkg 또는 .vpk가 들어 있어야 합니다.");
    expect("FAILED: Persona 4 Golden [gp] - install the game before its update", "실패: Persona 4 Golden [gp] - 업데이트보다 게임을 먼저 설치하세요");
    expect("FAILED: Persona 4 Golden [gd]", "실패: Persona 4 Golden [gd]");
    expect("Cleaning up extracted files", "압축을 푼 파일 정리 중");
    expect("Delete 2 source file(s) (3.4 GB) to free space?", "원본 파일 2개(3.4 GB)를 삭제해 공간을 확보할까요?");
    expect("Delete and free space", "삭제하고 공간 확보");
    expect("Keep the files", "파일 유지");
    expect("Deleted 2 source file(s).", "원본 파일 2개를 삭제했습니다.");
    expect("Kept source files.", "원본 파일을 그대로 두었습니다.");
    expect("Nothing to install.", "설치할 항목이 없습니다.");
    expect("Done. 1 item installed.", "완료. 1개를 설치했습니다.");
    expect("Done. 4 items installed.", "완료. 4개를 설치했습니다.");
    expect("Failed. Nothing was installed - see the log.", "실패했습니다. 설치된 항목이 없습니다 - 로그를 확인하세요.");
    expect("Done. 2 installed, 1 not.", "완료. 2개 설치, 1개 실패.");
    expect("Done. 2 installed, 1 not. 1 needs its own work.bin or zRIF.", "완료. 2개 설치, 1개 실패. 1개는 work.bin 또는 zRIF가 따로 필요합니다.");
    expect("Failed. Nothing was installed - see the log. 3 need their own work.bin or zRIF.",
        "실패했습니다. 설치된 항목이 없습니다 - 로그를 확인하세요. 3개는 work.bin 또는 zRIF가 따로 필요합니다.");
    // what has no translation stays: a message of the system, a name
    expect("filesystem error: status: Input/output error", "filesystem error: status: Input/output error");
    expect("", "");
    expect("{}", "{}");
    expect("OK: {0} is a title", "완료: {0} is a title");
    std::printf("translation: %d failure(s)\n", failures);

    // 3. Fonts and drawing
    const std::vector<uint8_t> standard = read_file(argv[1]), korean = read_file(argv[2]);
    if (has_fonts()) { failures++; std::printf("FAIL: fonts before set_fonts\n"); }
    if (!set_fonts(standard.data(), standard.size(), korean.data(), korean.size())) { failures++; std::printf("FAIL: set_fonts\n"); return 1; }
    const int latin = text_width("Vita3K", 26), hangul = text_width("설치", 26), mixed = text_width("Vita3K설치", 26);
    std::printf("widths at 26: 'Vita3K' %d, '설치' %d, together %d\n", latin, hangul, mixed);
    if (latin <= 0 || hangul <= 0 || std::abs(mixed - latin - hangul) > 2) { failures++; std::printf("FAIL: widths\n"); }

    // wrapping: a long name is one word
    const std::string long_name = localize("Package: UP1004-PCSE00120_00-PERSONA4GOLDEN00-A0100-V0100-58a3d7c1a1b0b3e5f7c9d2e4f6a8b0c1d3e5f7a9-with-an-even-longer-tail-of-letters-and-numbers-0123456789.pkg (decrypting, please wait)");
    const auto lines = wrap(long_name, 26, kW - 96, 3);
    for (const auto &line : lines) {
        std::printf("  line (%d px): %s\n", text_width(line, 26), line.c_str());
        if (text_width(line, 26) > kW - 96) { failures++; std::printf("FAIL: a line is too wide\n"); }
    }
    if (lines.size() < 2 || lines.size() > 3) { failures++; std::printf("FAIL: line count %zu\n", lines.size()); }
    const auto cut = wrap("하나 둘 셋 넷 다섯 여섯 일곱 여덟 아홉 열 열하나 열둘 열셋 열넷 열다섯", 26, 200, 2);
    if (cut.size() != 2 || cut.back().size() < 3 || cut.back().compare(cut.back().size() - 3, 3, "...") != 0) { failures++; std::printf("FAIL: cut text does not end in dots\n"); }
    for (const auto &line : cut) { std::printf("  cut line (%d px): %s\n", text_width(line, 26), line.c_str()); if (text_width(line, 26) > 200) { failures++; std::printf("FAIL: cut line too wide\n"); } }
    if (!wrap("", 26, 200, 3).empty() || !wrap("abc", 26, 200, 0).empty()) { failures++; std::printf("FAIL: empty wraps\n"); }
    if (wrap("W", 26, 1, 3).size() != 1) { failures++; std::printf("FAIL: a letter wider than the line\n"); }

    // the progress screen and the question, laid out like GfxUI::render and render_confirm
    {
        std::vector<uint8_t> px(static_cast<size_t>(kW) * kH * 4);
        fill(px, 0, 0, kW, kH, 0x16181effu);
        const Frame frame{ px.data(), kW * 4, kW, kH };
        draw_text_centered(frame, 90, localize("Vita3K - Installer"), 0xededf2ffu, 36);
        draw_block_centered(frame, 330, long_name, 0xc9cdd6ffu, 26, 3);
        const int barW = (kW * 66) / 100, barH = 46, barX = (kW - barW) / 2, barY = 396;
        fill(px, barX - 3, barY - 3, barW + 6, barH + 6, 0x3b414fffu);
        fill(px, barX, barY, barW, barH, 0x21252effu);
        fill(px, barX + 5, barY + 5, (barW - 10) * 42 / 100, barH - 10, 0x3aa0ffffu);
        draw_text_centered(frame, barY + barH + 20, "42%", 0xededf2ffu, 26);
        if (!pictures.empty())
            write_ppm((pictures + "installer_progress.ppm").c_str(), px);
    }
    {
        std::vector<uint8_t> px(static_cast<size_t>(kW) * kH * 4);
        fill(px, 0, 0, kW, kH, 0x16181effu);
        const Frame frame{ px.data(), kW * 4, kW, kH };
        draw_text_centered(frame, 90, localize("Vita3K - Installer"), 0xededf2ffu, 36);
        draw_block_centered(frame, 318, localize("game.zip holds a .pkg but no licence, and none was found next to it. Unpacking takes several minutes and will fail without one."), 0xc9cdd6ffu, 26, 4);
        draw_text_centered(frame, 426, "A  =  " + localize("Unpack anyway"), 0x3aa0ffffu, 26);
        draw_text_centered(frame, 482, "B  =  " + localize("Skip and enter a zRIF first"), 0xc9cdd6ffu, 26);
        if (!pictures.empty())
            write_ppm((pictures + "installer_question.ppm").c_str(), px);
    }
    // drawing next to and past the edges must not write outside the frame
    {
        std::vector<uint8_t> guard(static_cast<size_t>(64) * 4 * 20 + 256, 0xAB);
        const Frame small{ guard.data() + 128, 64 * 4, 64, 20 };
        draw_text(small, -30, -10, "가나다라 ABC", 0xffffffffu, 40);
        draw_text(small, 50, 10, "가나다라 ABC", 0xffffffffu, 40);
        for (size_t i = 0; i < 128; i++) if (guard[i] != 0xAB || guard[guard.size() - 1 - i] != 0xAB) { failures++; std::printf("FAIL: wrote outside the frame\n"); break; }
    }
    clear_fonts();
    if (has_fonts() || text_width("abc", 26) != 0) { failures++; std::printf("FAIL: fonts after clear_fonts\n"); }

    std::printf(failures ? "%d FAILURES\n" : "installer text host test passed (%d failures)\n", failures);
    return failures != 0;
}
