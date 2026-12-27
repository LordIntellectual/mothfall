// SPDX-License-Identifier: MPL-2.0
#include "campaign.hpp"
#include "input.hpp"
#include <chrono>
#include <filesystem>
#include <thread>

namespace {
using namespace mf;
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

int play(int argc, char **argv) {
    bool full = false, lite = false, reduced = false, mute = false, save = true;
    for (int i = 1; i < argc; ++i) {
        string_view arg(argv[i]);
        if (arg == "--fullscreen")
            full = true;
        else if (arg == "--lite")
            lite = true;
        else if (arg == "--reduced-fx")
            reduced = true;
        else if (arg == "--mute")
            mute = true;
        else if (arg == "--no-save")
            save = false;
        else if (arg == "--help") {
            std::puts("Mothfall  [--fullscreen] [--lite] [--reduced-fx] [--mute] [--no-save]");
            return 0;
        } else {
            std::fputs("Unknown option. See --help.\n", stderr);
            return 1;
        }
    }
#ifdef _WIN32
    std::unique_ptr<char, decltype(&SDL_free)> base(SDL_GetBasePath(), SDL_free);
    if (!base)
        throw std::runtime_error("Cannot find game folder");
    const string assets = string(base.get()) + "assets";
    const auto pid = GetCurrentProcessId();
#elif defined(__ANDROID__)
    const string assets = "assets";
    const auto pid = getpid();
    full = true;
#else
    const auto folder = fs::canonical("/proc/self/exe").parent_path();
    const string assets = (folder / "assets").string();
    const auto pid = getpid();
#endif
    Screen screen(false, full, 1280, 720, false);
    Draw draw(assets, lite, screen.window);
    Audio audio(assets, false);
    Game game(hash32(u32(Clock::now().time_since_epoch().count()) ^ u32(pid)));
    Controller player{game, screen, audio, {}};
    auto &ui = player.ui;
#ifdef __ANDROID__
    ui.touch = true;
#endif
    ui.reduced = reduced;
    ui.muted = mute;
    CampaignWriter writer;
    const string dir = save ? defaultDir() : string();
    if (save && dir.empty())
        ui.saveWarning = true;
    if (!dir.empty()) {
        const string path = dir + "/campaign.sav";
        std::error_code error;
        bool writable = writer.acquire(dir, path);
        bool loaded = loadProfile(path, game.profile);
        bool corrupt = !loaded && (fs::exists(nativePath(path), error) || error ||
                                   fs::exists(nativePath(path + ".bak"), error) || error);
        if (!writable || corrupt)
            ui.saveWarning = true;
        else
            game.onSave = [path, &ui](const Profile &profile) {
                ui.saveWarning = !saveProfile(path, profile);
            };
    }
    game.enterTitle();
    auto last = Clock::now(), next = last, mark = last;
    double ticks = 1, cost = 0;
    int count = 0;
    const auto frameTime = std::chrono::nanoseconds(1000000000 / (lite ? 30 : 60));
    while (!player.done) {
        std::this_thread::sleep_until(next);
        auto now = Clock::now();
        next = std::max(next + frameTime, now);
        player.pump();
        if (player.done)
            break;
        ticks += min(.20, std::chrono::duration<double>(now - last).count()) * hz;
        last = now;
        audio.update(ui.volume, ui.muted, false, ui.paused, scoreFor(game));
        while (ticks >= 1) {
            player.tick();
            ticks -= 1;
        }
        View(draw, game, ui, player.frames).render(screen);
        SDL_GL_SwapWindow(screen.window);
        const auto finish = Clock::now();
        cost += std::chrono::duration<double, std::milli>(finish - now).count();
        ++count;
        double elapsed = std::chrono::duration<double>(finish - mark).count();
        if (elapsed >= 1) {
            ui.cost = float(cost / count);
            ui.fps = float(count / elapsed);
            count = 0;
            cost = 0;
            mark = finish;
        }
    }
    return 0;
}
} // namespace
int main(int argc, char **argv) {
    try {
#ifdef _WIN32
        // Let setup detect an active game, including when the window is minimized.
        std::unique_ptr<void, decltype(&CloseHandle)> live(
            CreateEventW(nullptr, TRUE, TRUE, L"Local\\Mothfall.Player.Running"), CloseHandle);
#endif
        return play(argc, argv);
    } catch (const std::exception &error) {
#ifdef __ANDROID__
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Mothfall startup failed: %s", error.what());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Mothfall", error.what(), nullptr);
#elif defined(_WIN32)
        MessageBoxW(nullptr, L"Check that your graphics driver supports OpenGL 3.3 or newer. "
                             L"If the game files are missing, run Mothfall Setup again.",
                    L"Mothfall could not start", MB_ICONERROR | MB_OK);
#else
        std::fputs("Mothfall could not start. Check the assets folder and OpenGL 3.3 support.\n", stderr);
#endif
        return 1;
    }
}
