// SPDX-License-Identifier: MPL-2.0
#include "audio.hpp"
#include "sim.hpp"
#include <stdexcept>

using namespace mf;
namespace {
void check(bool ok, const char* what) {
    if (!ok)
        throw std::runtime_error(what);
}
int peak(const auto& samples) {
    int result = 0;
    for (int n : samples)
        result = std::max(result, std::abs(n));
    return result;
}
} // namespace
int main(int argc, char** argv) {
    try {
        check(argc >= 2, "pass the asset directory");
        Mixer bus(argv[1]);
        AudioBlock buffer{};
        for (int i = 0; i < soundCount; ++i) {
            for (int v : {0, 1}) {
                auto wave = synth(Sound(i), v);
                check(wave.size() % 2 == 0 && wave.size() > 100, "invalid stereo channel count");
                check(peak(wave) > 1000 && peak(wave) < 26000, "silent or clipping cue");
                check(wave.front() == 0 && std::abs(wave.back()) < 30, "click at voice boundary");
            }
            bus.play(Sound(i), i * 60);
        }
        int loudest = 0;
        for (int i = 0; i < 2 * hz; ++i) {
            bus.mixBlock(buffer, 100, false, true, false);
            loudest = max(loudest, peak(buffer));
        }
        check(loudest > 4000 && loudest < 32767, "mix limiter");
        check(peak(buffer) == 0, "synth voices did not terminate");
#ifdef MOTHFALL_MUSIC
        check(bus.song() == 0, "opening theme");
        int music = 0;
        for (int i = 0; i < 5 * hz; ++i) {
            bus.mixBlock(buffer, 65, false, false, false);
            music = max(music, peak(buffer));
        }
        check(music > 400, "theme did not play");
        for (int i = 0; i < 15; ++i)
            bus.mixBlock(buffer, 100, true, false, false);
        check(peak(buffer) == 0, "muting left audible output");
        Game g(118);
        check(scoreFor(g) == Score::Menu, "title cue");
        g.page = Page::Choice;
        check(scoreFor(g) == Score::Play, "draft cue");
        g.mobs.emplace_back();
        g.mobs.back().kind = sovereign;
        g.mobs.back().hp = 1;
        check(scoreFor(g) == Score::Boss, "boss during draft");
        g.mobs.back().hp = 0;
        check(scoreFor(g) == Score::Play, "defeated boss");
        g.page = Page::Results;
        check(scoreFor(g) == Score::Menu, "results cue");

        auto render = [&](Score score, int count) {
            for (int i = 0; i < count; ++i)
                bus.mixBlock(buffer, 100, false, false, false, score);
            return bus.song();
        };
        check(render(Score::Menu, hz * 60) == 0, "menu must loop");
        auto cue = [&](Score score, int slot) {
            for (int i = 0; i < hz; ++i)
                if (render(score, 1) == slot)
                    return i;
            throw std::runtime_error("cue transition timed out");
        };
        constexpr int length = 150 * hz;
        cue(Score::Play, 1);
        check(render(Score::Play, hz - 1) == 1 && peak(buffer) > 250, "combat cue");
        if (argc > 2 && string_view(argv[2]) == "--playlist") {
            cue(Score::Boss, 4);
            check(render(Score::Boss, hz - 1) == 4 && peak(buffer) > 250, "boss cue");
            auto boss = buffer;
            check(render(Score::Boss, length) == 4 && buffer == boss, "boss loop drift");
            cue(Score::Play, 1);
            render(Score::Play, hz);
            cue(Score::Boss, 4);
            check(render(Score::Boss, hz - 1) == 4 && buffer == boss, "boss cue did not restart");
        }
        if (argc > 2 && string_view(argv[2]) == "--rotation") {
            auto first = buffer;
            for (int slot = 1; slot <= 3; ++slot) {
                check(render(Score::Play, length - hz) == slot, "short track");
                check(render(Score::Play, 1) == slot % 3 + 1, "missed playlist boundary");
                render(Score::Play, hz - 1);
                check(peak(buffer) > 250, "silent track");
            }
            check(buffer == first, "playlist drift");
            // Verify a boss interrupts the second track without resetting it.
            render(Score::Play, length);
            check(bus.song() == 2, "second track");
            int fade = cue(Score::Boss, 4);
            render(Score::Boss, 12 * hz);
            cue(Score::Play, 2);
            check(render(Score::Play, length - hz - fade - 1) == 2, "lost combat position");
            check(render(Score::Play, 1) == 3, "combat restarted after boss");
            render(Score::Play, length - 3);
            cue(Score::Boss, 4);
            cue(Score::Play, 1);
        }
        check(render(Score::Menu, hz) == 0 && peak(buffer) > 250, "return to title");
#else
        check(bus.song() < 0, "disabled music should be silent");
#endif
        std::printf("%d stereo effects, peak %d, gain and mute checks passed.\n", soundCount, loudest);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Audio check failed. %s\n", e.what());
        return 1;
    }
}
