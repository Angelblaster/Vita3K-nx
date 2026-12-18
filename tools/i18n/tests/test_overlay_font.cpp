// Host test of the compact glyph pages of the overlay font (vita3k/overlay/src/font.cpp).
//
// Korean text is drawn twice, with the ordinary pages and with the Hangul gathered in compact pages the way the
// Switch build sets them up: the syllables of the Korean interface, then the common ones. Every character has
// to land in the same place with the same pixels, the interface has to fit in one compact page, and any text
// of common syllables in ten, where the ordinary pages need more than forty.
//
//   test_overlay_font <font directory with ltn0.pvf and kr0.pvf> [directory for pictures]
#include <overlay/font.h>
#include <overlay/hangul_common.h>
#include <lang/state.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

int g_log_errors = 0;
using namespace overlay;

static std::u32string utf32(const std::string &text) {
    std::u32string out;
    for (size_t i = 0; i < text.size();) {
        const unsigned char lead = text[i];
        char32_t code = lead; size_t length = 1;
        if ((lead & 0xE0) == 0xC0) { code = lead & 0x1F; length = 2; }
        else if ((lead & 0xF0) == 0xE0) { code = lead & 0x0F; length = 3; }
        else if ((lead & 0xF8) == 0xF0) { code = lead & 0x07; length = 4; }
        for (size_t j = 1; j < length; j++) code = (code << 6) | (static_cast<unsigned char>(text[i + j]) & 0x3F);
        out.push_back(code); i += length;
    }
    return out;
}

struct Rendered {
    std::vector<vertex> quads;   // four per character
    size3u atlas;
    std::vector<uint8_t> pixels; // a copy of the atlas
};

// A copy of every page of a font's atlas, one after the other, as the renderers upload them.
static std::vector<uint8_t> atlas_pixels(const font *f) {
    const size3u dims = f->get_glyph_data_dimensions();
    const size_t page = static_cast<size_t>(dims.width) * dims.height;
    std::vector<uint8_t> pixels(page * dims.depth);
    for (uint32_t index = 0; index < dims.depth; index++)
        std::copy_n(f->get_glyph_page(index), page, pixels.data() + page * index);
    return pixels;
}

static Rendered render(font *f, const std::u32string &text) {
    Rendered result;
    result.quads = f->render_text(text.c_str());
    result.atlas = f->get_glyph_data_dimensions();
    result.pixels = atlas_pixels(f);
    return result;
}

// The pixels of the atlas under one character quad, sampled at the size of the quad.
static std::vector<uint8_t> glyph_pixels(const Rendered &r, size_t character, int &w, int &h) {
    const vertex &a = r.quads[character * 4], &d = r.quads[character * 4 + 3];
    const float x0 = a.values[0], y0 = a.values[1], s0 = a.values[2], t0 = a.values[3];
    const float x1 = d.values[0], y1 = d.values[1], s1 = d.values[2], t1 = d.values[3];
    const int layer = static_cast<int>(std::floor(t0));
    w = static_cast<int>(std::lround((s1 - s0) * r.atlas.width));
    h = static_cast<int>(std::lround((t1 - t0) * r.atlas.height));
    (void)x0; (void)y0; (void)x1; (void)y1;
    std::vector<uint8_t> out(static_cast<size_t>(std::max(0, w)) * std::max(0, h));
    const int px = static_cast<int>(std::lround(s0 * r.atlas.width)), py = static_cast<int>(std::lround((t0 - layer) * r.atlas.height));
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            out[static_cast<size_t>(y) * w + x] = r.pixels[static_cast<size_t>(layer) * r.atlas.width * r.atlas.height + static_cast<size_t>(py + y) * r.atlas.width + (px + x)];
    return out;
}

// How many characters of the text are placed or drawn differently in the two renderings.
static void compare(const Rendered &before, const Rendered &after, const std::u32string &text, size_t &different_place, size_t &different_pixels) {
    different_place = different_pixels = 0;
    for (size_t i = 0; i < text.size(); i++) {
        for (int v = 0; v < 4; v++)
            for (int k = 0; k < 2; k++)
                if (std::fabs(before.quads[i * 4 + v].values[k] - after.quads[i * 4 + v].values[k]) > 0.001f) { different_place++; v = 4; break; }
        int w0, h0, w1, h1;
        const auto a = glyph_pixels(before, i, w0, h0), b = glyph_pixels(after, i, w1, h1);
        if (w0 != w1 || h0 != h1 || a != b) different_pixels++;
    }
}

static bool is_hangul(char32_t c) { return c >= 0xAC00 && c <= 0xD7A3; }

static void write_pgm(const char *path, const uint8_t *data, int w, int h) {
    std::ofstream out(path, std::ios::binary);
    out << "P5\n" << w << " " << h << "\n255\n";
    out.write(reinterpret_cast<const char *>(data), static_cast<std::streamsize>(w) * h);
}

// Draws the quads into a grey image the way the overlay shader does (bilinear sampling of the atlas layer).
static void write_line_image(const char *path, const Rendered &r, int width, int height, int origin_y) {
    std::vector<uint8_t> image(static_cast<size_t>(width) * height, 0);
    for (size_t q = 0; q + 3 < r.quads.size(); q += 4) {
        const vertex &a = r.quads[q], &d = r.quads[q + 3];
        const float x0 = a.values[0], y0 = a.values[1], x1 = d.values[0], y1 = d.values[1];
        const float s0 = a.values[2], t0 = a.values[3], s1 = d.values[2], t1 = d.values[3];
        const int layer = static_cast<int>(std::floor(t0));
        const uint8_t *page = r.pixels.data() + static_cast<size_t>(layer) * r.atlas.width * r.atlas.height;
        for (int y = static_cast<int>(std::floor(y0)); y < static_cast<int>(std::ceil(y1)); y++) {
            for (int x = static_cast<int>(std::floor(x0)); x < static_cast<int>(std::ceil(x1)); x++) {
                const float u = s0 + (s1 - s0) * ((x + 0.5f - x0) / (x1 - x0));
                const float v = (t0 - layer) + (t1 - t0) * ((y + 0.5f - y0) / (y1 - y0));
                if (u < s0 || u > s1 || v < (t0 - layer) || v > (t1 - layer)) continue;
                const int sx = std::clamp(static_cast<int>(u * r.atlas.width), 0, static_cast<int>(r.atlas.width) - 1);
                const int sy = std::clamp(static_cast<int>(v * r.atlas.height), 0, static_cast<int>(r.atlas.height) - 1);
                const int tx = x + 8, ty = y + origin_y;
                if (tx < 0 || ty < 0 || tx >= width || ty >= height) continue;
                image[static_cast<size_t>(ty) * width + tx] = std::max(image[static_cast<size_t>(ty) * width + tx], page[static_cast<size_t>(sy) * r.atlas.width + sx]);
            }
        }
    }
    write_pgm(path, image.data(), width, height);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        std::printf("usage: test_overlay_font <font directory> [directory for pictures]\n");
        return 2;
    }
    const std::string font_dir = std::string(argv[1]) + "/";
    const std::string pictures = argc > 2 ? std::string(argv[2]) + "/" : std::string();
    int failures = 0;
    const auto check = [&](bool ok, const char *what) { if (!ok) { failures++; std::printf("FAIL: %s\n", what); } };

    fontmgr::set_firmware_font_dir(font_dir);

    // 0. The language of the emulator's own screens
    const std::string english_cancel = lang::get(lang::str::cancel);
    lang::set_locale(2); // SCE_SYSTEM_PARAM_LANG_FRENCH
    const std::string french_cancel = lang::get(lang::str::cancel);
    check(french_cancel != english_cancel, "the French catalog is there");
    check(lang::ui(lang::str::cancel) == french_cancel, "without a frontend language the screens follow the system language");
    check(!lang::set_ui_locale("") && lang::ui(lang::str::cancel) == english_cancel,
        "an empty frontend language is English, whatever the system language");
    check(!lang::set_ui_locale("xx") && lang::ui(lang::str::quick_resume) == "Resume Game",
        "an unknown frontend language is English");
    check(lang::set_ui_locale("pt") && lang::ui(lang::str::cancel) != english_cancel
            && lang::ui(lang::str::cancel) != french_cancel,
        "the Portuguese of the launcher finds a catalog");
    check(lang::get(lang::str::cancel) == french_cancel, "the system language is left alone");
    lang::reset_defaults();
    check(lang::set_ui_locale("ko") && lang::ui(lang::str::quick_resume) != "Resume Game", "Korean quick menu");

    // The text of the quick menu and of the system dialogs, as one string per line
    std::vector<std::string> lines;
    for (int key = 0; key < static_cast<int>(lang::str::_count); key++)
        lines.push_back(lang::ui(static_cast<lang::str>(key)));
    std::string all;
    for (const std::string &line : lines) { all += line; all += ' '; }
    for (char &c : all) if (c == '\n') c = ' ';
    const std::u32string text = utf32(all);

    // The compact glyphs as vita3k/switch/main_switch.cpp sets them
    const std::vector<char32_t> interface_syllables = lang::hangul_syllables("ko");
    std::vector<char32_t> compact = interface_syllables;
    compact.insert(compact.end(), k_common_hangul.begin(), k_common_hangul.end());
    std::printf("Hangul syllables of the Korean catalog: %zu, common ones: %zu\n", interface_syllables.size(), k_common_hangul.size());
    check(!interface_syllables.empty() && interface_syllables.size() <= codepage::char_count, "the syllables of the interface fit in one page");
    check(std::is_sorted(interface_syllables.begin(), interface_syllables.end())
            && std::adjacent_find(interface_syllables.begin(), interface_syllables.end()) == interface_syllables.end(),
        "the syllables of the interface are sorted and unique");
    for (char32_t c : text)
        if (is_hangul(c))
            check(std::binary_search(interface_syllables.begin(), interface_syllables.end(), c), "every syllable of the text is in the list");

    // 1. The list itself: only Hangul syllables, each once, in the order given
    fontmgr::set_compact_glyphs({ U'가', U'A', U'가', U'나', 0x3131, U'다' });
    check(fontmgr::get_compact_glyphs() == std::vector<char32_t>({ U'가', U'나', U'다' }), "the list keeps Hangul syllables, each once");
    check(fontmgr::compact_place(U'가') == 0 && fontmgr::compact_place(U'다') == 2, "places follow the order given");
    check(fontmgr::compact_place(U'A') == -1 && fontmgr::compact_place(U'라') == -1 && fontmgr::compact_place(0x1F600) == -1, "no place outside the list");
    fontmgr::set_compact_glyphs({});
    check(fontmgr::compact_place(U'가') == -1, "an empty list has no places");

    // 2. The interface without compact pages: a page for every 256 code points that the text touches
    const Rendered before = render(fontmgr::get("Arial", 14), text);
    std::printf("interface, ordinary pages: %u (a megabyte each, for one font size)\n", before.atlas.depth);
    check(g_log_errors == 0, "no font errors without compact pages");
    check(before.atlas.depth > 32, "the ordinary pages of the interface are more than the renderer uploads at once");

    // 3. The interface with compact pages
    fontmgr::shutdown();
    fontmgr::set_firmware_font_dir(font_dir);
    fontmgr::set_compact_glyphs(compact);
    check(fontmgr::get_compact_glyphs().size() >= k_common_hangul.size(), "the list holds the common syllables");
    for (char32_t c : interface_syllables)
        check(fontmgr::compact_place(c) >= 0 && fontmgr::compact_place(c) < static_cast<int>(codepage::char_count), "the interface is in the first compact page");
    const Rendered after = render(fontmgr::get("Arial", 14), text);
    std::printf("interface, pages with compact glyphs: %u\n", after.atlas.depth);
    check(g_log_errors == 0, "no font errors with compact pages");
    check(after.atlas.depth <= 4, "the interface needs only a few pages");
    check(before.quads.size() == after.quads.size() && before.quads.size() == text.size() * 4, "four vertices per character either way");
    size_t different_place = 0, different_pixels = 0;
    compare(before, after, text, different_place, different_pixels);
    std::printf("interface: %zu characters compared, placed differently: %zu, drawn differently: %zu\n", text.size(), different_place, different_pixels);
    check(different_place == 0, "compact pages place every character of the interface as before");
    check(different_pixels == 0, "compact pages draw every character of the interface as before");

    // 4. A syllable outside the list keeps its ordinary page, and mixes with the others
    const std::u32string mixed = utf32("설정 뷁 Vita3K 트로피 12 / 34개");
    const unsigned pages_before_mixed = fontmgr::get("Arial", 14)->get_glyph_data_dimensions().depth;
    const Rendered mixed_render = render(fontmgr::get("Arial", 14), mixed);
    check(fontmgr::compact_place(U'뷁') == -1, "the test syllable is not in the list");
    check(mixed_render.atlas.depth == pages_before_mixed + 1, "a syllable outside the list adds one ordinary page");
    int w, h; const auto outside = glyph_pixels(mixed_render, 3, w, h);
    check(w > 4 && h > 4 && *std::max_element(outside.begin(), outside.end()) > 128, "the syllable outside the list is drawn");
    if (!pictures.empty())
        write_line_image((pictures + "overlay_mixed_line.pgm").c_str(), mixed_render, 420, 40, 26);

    // 5. Pictures for the eye: the first compact page and the menu
    if (!pictures.empty()) {
        font *f = fontmgr::get("Arial", 14);
        const auto dims = f->get_glyph_data_dimensions();
        const auto data = atlas_pixels(f);
        float x = 0, y = 0; const auto quad = f->get_char(interface_syllables.front(), x, y);
        const int layer = static_cast<int>(std::floor(quad.t0));
        write_pgm((pictures + "overlay_compact_page.pgm").c_str(), data.data() + static_cast<size_t>(layer) * dims.width * dims.height, dims.width, dims.height);
        std::string menu;
        for (auto key : { lang::str::quick_menu_title, lang::str::quick_resume, lang::str::quick_frame_generation, lang::str::quick_virtual_mouse,
                 lang::str::quick_trophies, lang::str::quick_cheats, lang::str::quick_settings, lang::str::quick_return_to_launcher, lang::str::quick_exit_emulator }) {
            menu += lang::ui(key); menu += '\n';
        }
        const Rendered r = render(f, utf32(menu));
        write_line_image((pictures + "overlay_quick_menu.pgm").c_str(), r, 300, 230, 26);
    }

    // 6. Any Korean text: every common syllable, as the names of a trophy list would bring them in. All the font
    // sizes of the overlays, each with its own pages.
    std::u32string every;
    for (size_t i = 0; i < k_common_hangul.size(); i++) {
        every.push_back(k_common_hangul[i]);
        if (i % 40 == 39) every.push_back(U' ');
    }
    const unsigned most_pages = static_cast<unsigned>((fontmgr::get_compact_glyphs().size() + codepage::char_count - 1) / codepage::char_count);
    std::printf("compact pages for every common syllable: %u\n", most_pages);
    check(most_pages <= 10, "every common syllable fits in ten compact pages");
    std::map<int, Rendered> compact_renders;
    for (int size : { 11, 12, 13, 14, 15, 16, 18, 20 }) {
        fontmgr::shutdown();
        fontmgr::set_firmware_font_dir(font_dir);
        Rendered r = render(fontmgr::get("Arial", size), every);
        check(r.quads.size() == every.size() * 4, "four vertices per character");
        if (r.quads.size() != every.size() * 4) continue;
        size_t empty = 0;
        for (size_t i = 0; i < every.size(); i++) {
            if (!is_hangul(every[i])) continue;
            int gw, gh; const auto pixels = glyph_pixels(r, i, gw, gh);
            if (gw < 4 || gh < 4 || *std::max_element(pixels.begin(), pixels.end()) < 128) empty++;
        }
        std::printf("size %d: %u pages, syllables without a glyph: %zu\n", size, r.atlas.depth, empty);
        // and the Latin page, for the spaces
        check(r.atlas.depth <= most_pages + 1, "no more pages than the list has");
        check(empty == 0, "every common syllable has its glyph");
        if (size == 13 || size == 20) compact_renders.emplace(size, std::move(r));
    }
    check(g_log_errors == 0, "no font errors at any size");
    if (!pictures.empty()) {
        fontmgr::shutdown();
        fontmgr::set_firmware_font_dir(font_dir);
        font *f = fontmgr::get("Arial", 20);
        render(f, every);
        const auto dims = f->get_glyph_data_dimensions();
        write_pgm((pictures + "overlay_compact_page_full.pgm").c_str(), atlas_pixels(f).data(), dims.width, dims.height);
    }

    // The same text on ordinary pages, at the smallest and the largest size that were kept
    fontmgr::shutdown();
    fontmgr::set_firmware_font_dir(font_dir);
    fontmgr::set_compact_glyphs({});
    for (const auto &[size, compact_render] : compact_renders) {
        const Rendered ordinary = render(fontmgr::get("Arial", size), every);
        compare(ordinary, compact_render, every, different_place, different_pixels);
        std::printf("size %d: ordinary pages %u, compact pages %u; placed differently: %zu, drawn differently: %zu\n",
            size, ordinary.atlas.depth, compact_render.atlas.depth, different_place, different_pixels);
        check(ordinary.atlas.depth > 40, "the ordinary pages of Korean text are more than forty");
        check(different_place == 0 && different_pixels == 0, "compact pages place and draw every common syllable as before");
    }

    // 7. No Korean font at all: empty glyphs, no crash
    fontmgr::shutdown();
    fontmgr::set_firmware_font_dir(font_dir + "no-such-directory/");
    fontmgr::set_compact_glyphs(compact);
    g_log_errors = 0;
    const Rendered missing = render(fontmgr::get("Arial", 14), utf32("게임 계속하기 abc"));
    check(missing.quads.size() == 11 * 4, "text without any font still yields its vertices");
    std::printf("font errors without fonts (expected): %d\n", g_log_errors);

    // 8. An empty list is the old behaviour
    fontmgr::shutdown();
    fontmgr::set_firmware_font_dir(font_dir);
    fontmgr::set_compact_glyphs({});
    const Rendered plain = render(fontmgr::get("Arial", 14), text);
    check(plain.atlas.depth == before.atlas.depth && plain.pixels == before.pixels, "an empty list changes nothing");

    std::printf(failures ? "%d FAILURES\n" : "font host test passed (%d failures)\n", failures);
    return failures != 0;
}
