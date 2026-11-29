// CONFLICT: Middle East Political Simulator — Linux/Windows port. Entry point (1000:b681 main).
//   conflict [--game DIR] [--scale N] [--original-bugs] [--maps original|redrawn] [--crt]
//            [--keys LIST [--shots DIR] [--headless]]
// Before the game a launcher offers the original or the redrawn maps (default original);
// --maps skips it, and so do scripted runs (--keys) unless --launcher is given.
// DIR must contain the original game files, including CONFLICT.EXE. Without --game they are
// looked for in a "conflict" folder next to the program, then next to the program itself, then in
// ./conflict and the current directory. --keys feeds a scripted
// key sequence (see parse_key_script) for testing; --shots saves a screenshot at every key wait.
// --original-bugs turns off the fixes listed in docs/ORIGINAL_BUGS.md (exact 1990 behaviour).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <optional>
#include <string>

#include "game/crt.hpp"
#include "game/dgroup.hpp"
#include "game/fixes.hpp"
#include "game/globals.hpp"
#include "game/save.hpp"
#include "game/startup.hpp"
#include "game/sys.hpp"
#include "game/ai.hpp"
#include "game/month.hpp"
#include "game/monthly.hpp"
#include "game/setup.hpp"
#include "game/ui.hpp"
#include "game/war.hpp"
#include "platform/assets.hpp"
#include "platform/dosfile.hpp"
#include "platform/ega.hpp"
#include "platform/host.hpp"
#include "platform/launcher.hpp"

#include <SDL3/SDL_main.h>  // on Windows: WinMain for a windowed program, UTF-8 argv

using namespace conflict;

namespace {

// Reports a start-up error on stderr and, unless headless, in a message box (the game is often
// started without a terminal: by double-click, or on Windows always).
int fail(const std::string& message, bool headless, int code = 1) {
    std::fprintf(stderr, "%s\n", message.c_str());
    if (!headless) show_error_box(message);
    return code;
}

std::string missing_files_message(const std::filesystem::path& dir) {
    return "The original game files were not found.\n\n"
           "They go in this folder:\n" + dos::path_utf8(std::filesystem::absolute(dir)) + "\n\n"
           "Download https://archive.org/download/conflict_201509/conflict.zip\n"
           "and unpack it. It contains a folder 'conflict' with the game files\n"
           "(Conflict.exe, ISRAEL.MP, ...): that folder must be the one above.\n"
           "Then start the game again. (Details: README, 'How to play'.)";
}

bool has_game_files(const std::filesystem::path& dir) {
    dos::set_game_dir(dir);
    return dos::resolve("CONFLICT.EXE").has_value();
}

// Everything in main() after setjmp: title, new game or load, then the monthly loop.
void run_game() {
    using namespace sys;
    g::fg_colour = 14;
    gfx_fill_rect(0, 0x27f, 0, 0x15d);
    g::fg_colour = 0;
    ui::draw_icon_border(99);
    startup::title_screen();
    bool load = g::loaded_game_flag != 0;
    do {
        if (load) {
            save::load_game();
            if (g::loaded_game_flag != 0) break;
        }
        load = true;
        setup::new_game();
        for (int n = 0; n < 7; ++n) ai::nation_turn(n);
        monthly::end_of_month();
    } while (g::loaded_game_flag != 0);
    for (;;) {
        monthly::build_digest();
        monthly::deliver_arms();
        month::player_month();
        ui::draw_status_bar();
        monthly::garrison_borders();
        std::memset(ds.ptr(g::kNewsText), 0, 0x9c4);
        g::news_count = 0;
        g::news_text_used = 0;
        monthly::covert_operations();
        for (int n = 0; n < 7; ++n)
            if (g::nation_status[n] != 10) ai::nation_turn(n);
        war::fight_wars();
        war::air_strikes();
        monthly::end_of_month();
        ++g::turn_count;
    }
}

int game_main() {
    g::fg_colour = 0;
    g::bg_colour = 15;
    crt::srand(crt::dos_time_hsec());
    startup::intro();
    // gfx_load_maps(); chdir(".."); gfx_load_pictures(); — assets are loaded before start-up,
    // all from the game directory (see re/NOTES.md on the chdir).
    startup::calibrate_delay();
    sys::wait_or_key(long(50000.0 / double(float(g::delay_calibration))));
    int jump = 0;  // setjmp(restart_jmpbuf)
    for (;;) {
        try {
            if (jump != 0) {
                g::menu_context = 0;
                g::font_small = g::font_etech;
                int choice = jump == 10
                                 ? ui::menu_popup(0x1e0, 0x28, 0x276, 0x5a, ds.str(0x5690), 0)  // "The End..?New Conflict?Exit?"
                                 : ui::menu_popup(200, 0x46, 400, 0x78, ds.str(g::menu_texts[0]), 0);
                if (choice == 2) return 0;  // Exit
            }
            run_game();
        } catch (const crt::Restart& r) {
            jump = r.value;
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::filesystem::path game;
    bool game_given = false;
    int scale = 2;
    std::string keys;
    std::filesystem::path shots;
    bool headless = false;
    std::optional<MapStyle> maps;
    bool force_launcher = false;
    bool crt_filter = false;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--game") && i + 1 < argc) game = dos::utf8_path(argv[++i]), game_given = true;
        else if (!std::strcmp(argv[i], "--scale") && i + 1 < argc) scale = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--keys") && i + 1 < argc) keys = argv[++i];
        else if (!std::strcmp(argv[i], "--shots") && i + 1 < argc) shots = dos::utf8_path(argv[++i]);
        else if (!std::strcmp(argv[i], "--headless")) headless = true;
        else if (!std::strcmp(argv[i], "--original-bugs")) fixes::set_enabled(false);
        else if (!std::strcmp(argv[i], "--maps") && i + 1 < argc && !std::strcmp(argv[i + 1], "original")) maps = MapStyle::Original, ++i;
        else if (!std::strcmp(argv[i], "--maps") && i + 1 < argc && !std::strcmp(argv[i + 1], "redrawn")) maps = MapStyle::Redrawn, ++i;
        else if (!std::strcmp(argv[i], "--launcher")) force_launcher = true;
        else if (!std::strcmp(argv[i], "--crt")) crt_filter = true;
        else {
            return fail("usage: conflict [--game DIR] [--scale N] [--original-bugs] [--maps original|redrawn]\n"
                        "                [--crt] [--keys LIST [--shots DIR] [--headless]]",
                        headless, 2);
        }
    }
    if (game_given) {
        if (!has_game_files(game))
            return fail(missing_files_message(game), headless);
    } else {
        const std::filesystem::path here = program_dir();
        bool found = false;
        for (const auto& dir : {here / "conflict", here, std::filesystem::path("conflict"), std::filesystem::path(".")})
            if (has_game_files(dir)) { found = true; break; }
        if (!found)
            return fail(missing_files_message(here / "conflict"), headless);
    }
    std::string err;
    auto exe = dos::resolve("CONFLICT.EXE");
    if (!ds.load(*exe, err)) return fail(err, headless);
    Assets assets;
    if (!assets.load(err)) return fail(err, headless);
    ega::Ega screen;
    Host host(screen);
    if (!keys.empty()) {
        std::vector<uint16_t> script;
        if (!parse_key_script(keys, script, err)) {
            return fail(err, headless, 2);
        }
        host.set_script(std::move(script));
        if (!shots.empty()) {
            std::filesystem::create_directories(shots);
            host.set_shot_dir(shots);
        }
    }
    if (headless ? !host.open_headless() : !host.open("CONFLICT", scale)) return 1;
    host.set_crt(crt_filter);
    try {
        if (!maps && (keys.empty() || force_launcher)) {
            maps = run_launcher(host, screen, assets);
            if (!maps) return 0;  // Esc
        }
        if (maps == MapStyle::Redrawn) assets.use_redrawn_maps();
        sys::attach(screen, &host, assets);
        return game_main();
    } catch (const QuitRequested&) {
        return 0;
    }
}
