// SPDX-License-Identifier: MPL-2.0
#include "device_mixer.hpp"
#include "input.hpp"
#include <SDL_opengl.h>
#include <filesystem>
#include <stdexcept>
using namespace mf;
void verify(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
void checkDeviceAudio(const string& assets) {
    // Feed the same mixer sequence to a variable-size audio device and to a
    // block renderer. No game updates happen during each two-second interval.
    Mixer reference(assets);
    DeviceMixer device(assets);
    constexpr size_t frames[] = {4360, 3840, 512, 192, 4096, 8192, 882, 240, 128};
    int frame = 0;
    auto segment = [&](Score score, bool paused, bool mute) {
        device.update(75, mute, false, paused, score);
        reference.play(Sound::Volley, frame);
        device.play(Sound::Volley, frame);
        vector<Uint8> expected, actual(2 * hz * sizeof(AudioBlock), 0xcd);
        for (int i = 0; i < 2 * hz; ++i) {
            AudioBlock block{};
            reference.mixBlock(block, 75, mute, false, paused, score);
            const auto* data = reinterpret_cast<const Uint8*>(block.data());
            expected.insert(expected.end(), data, data + sizeof(block));
            ++frame;
        }
        size_t pos = 0, request = 0;
        while (pos < actual.size()) {
            const size_t bytes = frames[request++ % std::size(frames)] * 2 * sizeof(Sint16);
            const size_t count = min(bytes, actual.size() - pos);
            DeviceMixer::callback(&device, actual.data() + pos, int(count));
            pos += count;
        }
        verify(actual == expected, "device callback skipped, repeated or padded audio");
    };
    segment(Score::Menu, false, false);
    segment(Score::Play, false, false);
    segment(Score::Play, true, false);
    segment(Score::Boss, false, false);
    segment(Score::Play, false, true);
    segment(Score::Play, false, false);
}
int main(int argc, char **argv) {
    verify(argc >= 2, "missing assets");
    checkDeviceAudio(argv[1]);
    Screen screen(true, false, 1280, 720, false);
    Draw draw(argv[1], false, screen.window);
    Mixer mixer(argv[1]);
    AudioBlock block{};
    auto music = [&](Score score, int expected) {
        int loud = 0;
        for (int i = 0; i < hz; ++i) {
            mixer.mixBlock(block, 100, false, false, false, score);
            if (i >= hz / 2)
                for (int sample : block)
                    loud = max(loud, std::abs(sample));
        }
        verify(mixer.song() == expected && loud > 300, "music playback");
    };
    Audio audio(argv[1], true);
    Game g(118);
    Controller c{g, screen, audio, {}};
    auto wait = [&](int seconds) {
        for (int n = 0; n < seconds * hz; ++n)
            c.tick();
    };
    auto show = [&](string label) {
        View(draw, g, c.ui, c.frames).render(screen);
        verify(glGetError() == GL_NO_ERROR, "graphics");
        if (argc > 2)
            verify(screen.saveFrame(string(argv[2]) + "/" + label + ".png"), "preview");
        SDL_GL_SwapWindow(screen.window);
    };
    verify(defaultDir().ends_with("mothfall-player"), "save path");
    c.key(SDLK_TAB);
    wait(120);
    verify(g.page == Page::Title && g.tick == 0, "title requires input");
    music(scoreFor(g), 0);
    show("title");
    c.key(SDLK_DOWN);
    c.key(SDLK_RETURN);
    wait(60);
    verify(g.page == Page::Hangar, "armory requires input");
    c.key(SDLK_ESCAPE);
    c.mouse(titleButtons[0].mid(), true);
    verify(g.page == Page::Combat, "start");
    music(scoreFor(g), 1);
    music(Score::Boss, 4);
    music(scoreFor(g), 1);
    verify(g.pilotFrame() == idleFrame, "standing at launch");
    auto start = g.pos;
    wait(3);
    verify((g.pos - start).sq() == 0 && !g.dash && g.dashCD == 0, "idle position");
    verify(g.pilotFrame() == idleFrame, "standing while firing");
    verify(g.stats.kills || !g.shots.empty() || !g.fields.empty(), "weapons");
    g.stepFrame({{1, 0}, false});
    verify(g.pos.x > start.x && g.pilotFrame() != idleFrame, "move");
    auto stopped = g.pos;
    c.tick();
    verify((g.pos - stopped).sq() == 0 && g.pilotFrame() == idleFrame, "release");
    for (Vec direction : array<Vec, 4>{{{0, -1}, {0, 1}, {-1, 0}, {1, 0}}}) {
        for (int tick = 0; tick < 14; ++tick)
            g.stepFrame({direction, false});
        verify(g.pilotFrame() != idleFrame, "resume running");
        stopped = g.pos;
        c.tick();
        verify(g.pilotFrame() == idleFrame && (g.pos - stopped).sq() == 0, "stop from any direction");
    }
    g.stepFrame({{0, 1}, true});
    verify(g.dash && g.dashCD > 0, "dash");
    while (g.dash) {
        c.tick();
        verify(g.pilotFrame() != idleFrame, "complete the dash before standing");
    }
    c.tick();
    verify(g.pilotFrame() == idleFrame, "standing after dash");
    wait(1);
    stopped = g.pos;
    wait(1);
    verify((g.pos - stopped).sq() == 0, "dash completion");
    show("combat");
    SDL_Event e{};
    e.type = SDL_WINDOWEVENT;
    e.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    SDL_PushEvent(&e);
    c.pump();
    auto t = g.tick;
    wait(3);
    verify(c.ui.paused && g.tick == t, "focus loss");
    show("pause");
    c.key(SDLK_ESCAPE);
    g.stats.xp = g.required();
    c.tick();
    t = g.tick;
    wait(90);
    verify(g.page == Page::Choice && g.tick == t, "draft requires input");
    auto card = g.cards[2];
    show("cards");
    c.key(SDLK_3);
    verify(g.page == Page::Combat && g.mounts[card.w].rank == card.tier, "key pick");
    g.prepareCards();
    c.mouse(cardBox(1).mid(), true);
    verify(g.page == Page::Combat, "click pick");
    g.prepareCards();
    c.key(SDLK_RIGHT);
    verify(g.choice == 1, "arrow selection");
    c.key(SDLK_RETURN);
    verify(g.page == Page::Combat, "confirm pick");
    int saves = 0;
    g.onSave = [&](const Profile &) { ++saves; };
    g.end("Silk Scout");
    c.key(SDLK_RETURN);
    verify(g.page == Page::Results, "keep death transition");
    wait(120);
    verify(g.page == Page::Results && g.profile.runs == 1 && saves == 1, "debrief requires input");
    show("report");
    c.key(SDLK_t);
    wait(30);
    verify(g.page == Page::Title, "return");
    c.key(SDLK_RETURN);
    verify(g.page == Page::Combat && g.profile.runs == 1, "next run");
    c.back();
    c.ui.touch = true;
    auto tap = [&](Vec p) {
        c.finger(SDL_FINGERDOWN, 1, p);
        c.finger(SDL_FINGERUP, 1, p);
    };
    tap(titleButtons[1].mid());
    tap(armoryBox(7).mid());
    verify(g.page == Page::Hangar && c.ui.hangar == 7, "touch armory");
    tap(backPad.mid());
    tap(titleButtons[2].mid());
    tap(guideBox(11).mid());
    verify(g.page == Page::FieldGuide && c.ui.guide == 11, "touch field guide");
    tap(backPad.mid());
    tap(optionsPad.mid());
    tap({500, 432});
    verify(c.ui.paused && c.ui.swapped, "switch steering side");
    tap({500, 216});
    tap(titleButtons[0].mid());
    verify(g.page == Page::Combat && !c.ui.paused, "touch launch");
    start = g.pos;
    c.finger(SDL_FINGERDOWN, 0, {920, 505});
    c.finger(SDL_FINGERMOTION, 0, {928, 505});
    c.tick();
    verify((g.pos - start).sq() == 0 && g.pilotFrame() == idleFrame, "stick dead zone");
    c.finger(SDL_FINGERMOTION, 0, {1040, 505});
    tap(c.ui.dashCenter());
    c.tick();
    verify(g.pos.x > start.x && g.dash && c.ui.steering, "two-finger dash");
    show("touch");
    c.finger(SDL_FINGERUP, 0, {1040, 505});
    while (g.dash)
        c.tick();
    c.tick();
    verify(g.pilotFrame() == idleFrame, "release during dash");
    c.finger(SDL_FINGERDOWN, 0, {960, 505});
    c.finger(SDL_FINGERMOTION, 0, {900, 505});
    c.tick();
    verify(g.pilotFrame() != idleFrame, "stick starts running");
    c.finger(SDL_FINGERUP, 0, {900, 505});
    c.tick();
    verify(g.pilotFrame() == idleFrame, "finger up stops running");
    show("touch-idle");
    c.finger(SDL_FINGERDOWN, 0, {960, 505});
    tap(pausePad.mid());
    verify(!c.ui.steering && c.ui.paused, "pause drops thumb");
    c.key(SDLK_AC_BACK);
    wait(1);
    stopped = g.pos;
    c.finger(SDL_FINGERMOTION, 0, {940, 520});
    c.tick();
    verify((g.pos - stopped).sq() == 0, "no stale touch after pause");
    c.finger(SDL_FINGERDOWN, 0, {940, 520});
    g.stats.xp = g.required();
    c.tick();
    tap(cardBox(2).mid());
    verify(g.page == Page::Choice && !c.ui.steering, "no accidental upgrade");
    wait(1);
    tap(cardBox(2).mid());
    verify(g.page == Page::Combat, "touch upgrade");
    g.end("Silk Scout");
    wait(3);
    tap(replayPad.mid());
    verify(g.page == Page::Combat && g.profile.runs == 2, "touch replay");
    tap(pausePad.mid());
    tap({460, 540});
    verify(c.ui.paused, "confirm leaving a run");
    tap({460, 540});
    verify(g.page == Page::Title && !c.ui.paused, "return to title");
    std::puts("Player checks passed.");
}
