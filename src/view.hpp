// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "gfx.hpp"
#include "gamepad.hpp"
#include "sim.hpp"
#include "preferences.hpp"

namespace mf {
inline constexpr Box pausePad{940, 13, 80, 80}, optionsPad{67, 645, 205, 61};
inline constexpr Box backPad{62, 626, 192, 70};
inline constexpr Box replayPad{70, 612, 213, 70}, titlePad{299, 612, 213, 70};

struct Options : Preferences {
    PadHints pad{};
    bool touch = false, swapped = false, steering = false;
    Vec anchor{}, stick{};
    Vec dashCenter() const { return {swapped ? 146.f : 1134.f, 518}; }
    Vec stickCenter() const { return steering ? anchor : Vec{swapped ? 1120.f : 160.f, 510}; }
    bool paused = false, muted = false, quiet = false, reduced = false;
    bool showStats = false, saveWarning = false;
    int index = 0, guide = 0, hangar = 0, partner = 0, setting = 0;
    int activity = 0, confirm = 0, mouseTtl = 0;
    int volume = 65;
    float fps = 60, cost = 0;
    Vec mouse{};
};
struct Lamp {
    Vec pos;
    float size;
    Ink tint;
};
struct View {
    Draw& d;
    const Game& game;
    const Options& ui;
    int frame;
    float t, real;
    Vec cam;
    array<Lamp, 64> lamps{};
    int lampCount = 0;
    Ink accent;

    View(Draw& draw, const Game& state, const Options& opt, int frames);
    void render(const Screen& screen);
    Vec at(Vec world) const { return world - cam; }
    void light(Vec p, float rad, Ink c);
    void ground();
    void moon();
    void scenery(int i, int j, Vec a, float w, float h, u32 key);
    Vec cast(Vec p, float strength) const;
    void scene();
    void pilot(Vec p);
    void flight(bool shadow);
    void collapse(Vec p, int age);
    void enemy(const Enemy& m, bool shadow);
    void prize(const Drop& drop);
    void shot(const Ammo& s);
    void hazard(const Ground& f);
    void effect(const Fx& f);
    void warnings();
    void sparkle(Vec p, float size, Ink color);
    void target(Vec p, float r, Ink color, float angle);
    void titleArt();
    void logo(float x, float y, float scale);
    void title();
    void launchBadge(float x, float y, float w, float h);
    void titleHint();
    void cardHint();
    void reportHint();
    void libraryHint();
    void playSetting();
    void soundSetting();
    const char* playLabel() const;
    const char* selectedLabel() const;
    const char* modeLabel() const;
    void hangar();
    void fieldGuide();
    void assistMenu();
    void assistGround();
    void assistSprites();
    void assistOverlay();
    void hud();
    void dashGauge(Vec p, bool large);
    void draft();
    void report();
    void overlay();
    void touchControls();
    void badge(int w, int rank, Vec p, float scale);
    void settingRow(int i, string_view label, string_view status);
};
constexpr Ink white = 0xfff7e7, gold = 0xffc34c, red = 0xff414e, aqua = 0x50eddc, ice = 0x7de7ff,
              muted = 0x9aafca, ink = 0x080f21, blue = 0x3778d7, orange = 0xff7833;
inline constexpr array<Box, 4> titleButtons = {Box{67, 330, 365, 64}, Box{67, 404, 325, 48},
                                               Box{67, 461, 325, 48}, Box{67, 518, 325, 48}};
inline constexpr Box assistTry{870, 610, 333, 69}, assistBack{67, 610, 190, 69};
inline constexpr Box assistPrev{866, 70, 78, 66}, assistNext{1126, 70, 78, 66};
inline constexpr Box rerollPad{488, 592, 304, 62};
inline Box cardBox(int i) {
    return {125.f + 350 * i, 187, 330, 368};
}
inline Box guideBox(int i) {
    return {63.f + (i % 6) * 107, 184.f + (i / 6) * 128, 96, 114};
}
inline Box armoryBox(int i) {
    return {62.f + (i % 5) * 128, 184.f + (i / 5) * 115, 116, 103};
}
inline bool inView(Vec p, float r = 0) {
    return p.x >= -r && p.x <= width + r && p.y >= -r && p.y <= height + r;
}
} // namespace mf
