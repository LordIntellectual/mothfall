// SPDX-License-Identifier: MPL-2.0
#include "view.hpp"
#include <cctype>

namespace mf {
namespace {
string upper(string s) {
    for (char& c : s)
        c = char(std::toupper((unsigned char)c));
    return s;
}
string grouped(int value) {
    auto s = std::to_string(value);
    for (int i = int(s.size()) - 3; i > 0; i -= 3)
        s.insert(size_t(i), 1, ',');
    return s;
}
void arrow(Draw& d, Vec p, float h, Ink c) {
    Vec a{h * .45f, 0}, b{h * .7f, h};
    d.quad(p - b, p - b + a, p + a, p, c);
    d.quad(p, p + a, p + Vec{-b.x, b.y} + a, p + Vec{-b.x, b.y}, c);
}
void key(Draw& d, float x, float y, string_view bind, string_view action, float w, Ink col = white) {
    d.cut(x, y - 11, w, 22, 3, Ink(0xc2e3ff, .22f));
    d.text(bind, x + w * .5f, y, 12, col, Mono, Center, .36f);
    d.text(action, x + w + 9, y, 13, Ink(0xbbcbe1), Bold, Left, .24f);
}
void pad(Draw& d, Box b, string_view label) {
    d.cut(b.x, b.y, b.w, b.h, 10, aqua.fade(.78f));
    d.cut(b.x + 2, b.y + 2, b.w - 4, b.h - 4, 9, Ink(0x10203c));
    d.text(label, b.mid().x, b.mid().y, 21, white, Heavy, Center, 1);
}
} // namespace
#include "presentation.inc"
void View::titleArt() {
    float a = std::sin(real * .32f) * 3;
    float b = std::cos(real * .48f) * 2.5f;
    d.sprite({KeyArt}, center + Vec{a, b}, 1290, 726);
    d.gradient(0, 0, 546, 720, Ink(0x02071b, .44f), Ink(0x02071b, 0), true);
    d.gradient(0, 577, 1280, 143, Ink(0x010723, 0), Ink(0x020618, .84f));
    Vec shift = {a, b};
    for (int k = 0; k < 2; ++k) {
        Vec eye = shift + Vec{1119.f + 16 * k, 66};
        d.glow(eye, 24, red.fade(.42f + .18f * std::sin(real * 2.91f)));
        d.glow(eye, 57, red.fade(.51f), .089f);
    }
    for (int i = 0; i < 108; ++i) {
        float f = noise(i * 537);
        float x = wrap(noise(i + 237) * 1300 + real * (12 + f * 27), 1300.f);
        float y = 719 - wrap(noise(i + 943) * 760 + real * (22 + 26 * f), 760.f);
        float phase = real * (1 + f * 4) + i;
        float u = .57f - .43f * std::sin(phase);
        Vec p{x + std::sin(phase) * 5, y};
        if (x < 527 && y < 498)
            u *= .49f;
        Ink c = (f > .65f ? orange : f > .37f ? red : gold).fade(.85f * u);
        d.glow(p, 6 + f * 11, c.fade(.65f));
        d.line(p, p + Vec{f * 4 + 1, -f * 5}, 1 + f * 1.4f, c.lit(1.5f), .9f);
    }
    for (int i = 0; i < 7; ++i) {
        auto p = shift + Vec{317 + noise(44 + i) * 278, 501 + noise(93 + i) * 184};
        d.glow(p, 39, ice.fade(.17f + .13f * std::sin(real * 2 + i)), .1f);
    }
    if (game.page != Page::Title)
        d.block(0, 0, width, height, Ink(0x060b21, .86f));
}
void View::logo(float x, float y, float scale) {
    // Nine-row, hand-lettered arcade logotype. Each row carries its own
    // bevel colour and shear so the highlight edges stay on the pixel grid.
    constexpr array<array<int, 9>, 8> lettering = {{{0xc3, 0xe7, 0xff, 0xff, 0xdb, 0xdb, 0xc3, 0xc3, 0xc3},
                                                    {0x7e, 0xff, 0xe7, 0xe7, 0xe7, 0xe7, 0xe7, 0xff, 0x7e},
                                                    {0xff, 0xff, 0x3c, 0x3c, 0x3c, 0x3c, 0x3c, 0x3c, 0x3c},
                                                    {0xe7, 0xe7, 0xe7, 0xff, 0xff, 0xe7, 0xe7, 0xe7, 0xe7},
                                                    {0xff, 0xff, 0xe0, 0xfe, 0xfe, 0xe0, 0xe0, 0xe0, 0xe0},
                                                    {0x3c, 0x7e, 0xff, 0xe7, 0xe7, 0xff, 0xff, 0xe7, 0xe7},
                                                    {0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xff, 0xff},
                                                    {0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xff, 0xff}}};
    constexpr u32 ramp[] = {0xfffbdc, 0xffefac, 0xffdc72, 0xffbe42, 0xff9c32,
                            0xff8131, 0xff562e, 0xfc3d2e, 0xe52236};
    float unit = scale * 6.65f;
    float h = scale * 10.f;
    float mid = x + unit * 36.8f;
    d.glow({mid, y + 65 * scale}, 317 * scale, Ink(0xf92335, .24f), .47f);
    d.glow({mid, y + 94 * scale}, 285 * scale, Ink(0xff4c24, .34f), .09f);
    for (int layer = 0; layer < 5; ++layer) {
        for (int letter = 0; letter < 8; ++letter) {
            for (int j = 0; j < 9; ++j) {
                int bits = lettering[letter][j];
                float xx = x + (letter * 9 + (8 - j) * .264f) * unit;
                float yy = y + h * j;
                for (int col = 0; col < 8;) {
                    if (!(bits & (128 >> col))) {
                        ++col;
                        continue;
                    }
                    int start = col;
                    while (col < 8 && (bits & (128 >> col)))
                        ++col;
                    float l = xx + start * unit, w = (col - start) * unit;
                    if (layer == 0)
                        d.block(l - 7 * scale, yy - 6 * scale, w + 13 * scale, h + 25 * scale, Ink(0x030720));
                    if (layer == 1)
                        d.block(l - 4 * scale, yy + 2 * scale, w + 6 * scale, h + 10 * scale, Ink(0xb71735));
                    if (layer == 2)
                        d.block(l - 3 * scale, yy - 2 * scale, w + 6 * scale, h + 7 * scale, Ink(0x4c0922));
                    if (layer == 3)
                        d.block(l - 1 * scale, yy - 1 * scale, w + 2 * scale, h + 2 * scale, Ink(0xffae4d));
                    if (layer == 4) {
                        d.block(l, yy, w, h + .25f, Ink(ramp[j]));
                        d.block(l, yy, 2 * scale, h, Ink(0xfff6bd, .46f));
                        d.block(l + w - 2 * scale, yy, 2 * scale, h, Ink(0x830922, .32f));
                        if (!j)
                            d.block(l, yy, w, 3 * scale, white);
                    }
                }
            }
        }
    }
    for (int i = 0; i < 2; ++i) {
        float side = i ? 1 : -1;
        float edge = mid + side * 140 * scale;
        for (int k = 0; k < 3; ++k) {
            float yy = y - (36 - 7 * k) * scale;
            float from = edge + (k - 1) * side * 2 * scale;
            float to = edge + side * (79 - 19 * k) * scale;
            d.quad({from, yy}, {to, yy}, {to - side * 6 * scale, yy + 4 * scale}, {from, yy + 4 * scale},
                   k ? red : gold);
        }
    }
    d.shadowText("NIGHTFIRE", mid + 2, y - 28 * scale, 36 * scale, white, Heavy, Center, 7 * scale);
    d.glow({mid, y + 111 * scale}, 258 * scale, Ink(0xfb2642, .58f), .035f);
    float glint = .5f + .5f * std::cos(real * 3.8f);
    sparkle({x + 76 * scale, y}, (13 + glint * 14) * scale, white.fade(.5f + .5f * glint));
    sparkle({x + 384 * scale, y + 68 * scale}, (17 - glint * 8) * scale, white.fade(.84f));
}
void View::title() {
    logo(53, 175, 1.f);
    d.shadowText("AFTER DARK   /   SURVIVAL ARCADE", 288, 308, 14, Ink(0xf9cca9), Mono, Center, 2.5f);
    const char* labels[] = {"LAUNCH RUN", "ARMORY", "FIELD GUIDE", "ASSISTS"};
    for (int i = 0; i < int(titleButtons.size()); ++i) {
        auto [x, y, w, h] = titleButtons[i];
        bool on = ui.index == i;
        Ink bg = i == 0 ? gold : Ink(0x132447, .88f);
        if (on && i != 0)
            bg = aqua;
        if (i == 0 && !on)
            bg = Ink(0xd77b2d);
        Ink fg = on || i == 0 ? ink : white;
        float shift = on ? 6.f : 0.f;
        x += shift;
        d.cut(x - 2, y + 4, w + 4, h + 2, 9, Ink(0x020719, .9f), 9);
        d.cut(x - 1, y - 1, w + 2, h + 2, 9, on ? white : Ink(0x48608d, .78f), 9);
        d.cut(x, y, w, h, 9, bg, 9);
        if (i == 0) {
            launchBadge(x, y, w, h);
        }
        if (on) {
            arrow(d, {x + 36 + std::sin(real * 6) * 2, y + h * .5f}, 10, fg);
            arrow(d, {x + 46 + std::sin(real * 6) * 2, y + h * .5f}, 10, fg);
        } else
            d.diamond({x + 35, y + h * .5f}, 5, i == 0 ? ink : aqua);
        d.text(labels[i], x + 65, y + h * .5f, i == 0 ? 26 : 21, fg, Heavy, Left, 1.5f);
        if (i)
            for (int k = 0; k < 3; ++k)
                d.line({x + w - 33 + 9 * k, y + h - 13}, {x + w - 26 + 9 * k, y + 13}, 3, fg.fade(.27f));
    }
    float blink = .64f + .36f * std::cos(real * 4.4f);
    d.glow({80, 587}, 23, aqua.fade(blink * .6f));
    d.diamond({80, 587}, 4.4f, aqua.fade(blink));
    titleHint();
    d.shadowText(fmt("SORTIE  %03d", game.profile.runs + 1), 304, 587, 13, muted, Mono, Left, 1.f);
    if (game.profile.nextMoon())
        d.shadowText("BLOOD MOON   /   +25% CINDERS", 72, 609, 16, 0xff7183, Mono, Left, 1.45f);
    if (ui.pad.active) {
        key(d, 68, 677, ui.pad.accept, "Select", 64);
        key(d, 220, 677, ui.pad.pause, "Options", 80);
    } else if (ui.touch)
        pad(d, optionsPad, "OPTIONS");
    else {
        key(d, 68, 677, "ENTER", "Select", 54);
        key(d, 199, 677, "ESC", "Options", 38);
        key(d, 324, 677, "F11", "Fullscreen", 39);
    }
    d.shadowText("BEST", 1038, 676, 14, gold, Mono, Left, 2);
    d.shadowText(grouped(game.profile.best), 1218, 675, 23, white, Heavy, Right, 1, 112);
}
void View::badge(int w, int rank, Vec p, float scale) {
    float r = 22 * scale;
    Ink c = blueprints[w].color;
    d.cut(p.x - r, p.y - r, r * 2, r * 2, 6, c.fade(.82f));
    d.cut(p.x - r + 1, p.y - r + 1, r * 2 - 2, r * 2 - 2, 5, Ink(0x080e20, .97f));
    d.glow(p, r * 1.15f, c.fade(.32f));
    d.sprite(weaponSprite(w), p - Vec{0, 2}, r * 1.65f, r * 1.65f);
    d.cut(p.x + r * .20f, p.y + r * .32f, r * .91f, r * .74f, 3, c);
    d.text(std::to_string(rank), p.x + r * .65f, p.y + r * .68f, 12.6f * scale, ink, Mono, Center);
}
void View::warnings() {
    for (auto& m : game.mobs) {
        if (!m.boss())
            continue;
        Vec p = at(m.p);
        if (inView(p, -32))
            continue;
        Vec dir = (p - center).unit();
        Vec q = center + dir * min(586.f / max(.01f, std::abs(dir.x)), 236.f / max(.01f, std::abs(dir.y)));
        d.glow(q, 39, Ink(m.spec().color, .68f));
        d.tri(q + dir * 16, q - dir * 7 - dir.perp() * 10, q - dir * 7 + dir.perp() * 10, m.spec().color);
    }
}
void View::dashGauge(Vec p, bool large) {
    const float r = large ? 76 : 41;
    const bool ready = game.dashCD == 0;
    const Ink tint = ready ? gold : ice;
    const int tenths = (game.dashCD * 10 + hz - 1) / hz;
    d.disk(p, r + 2, ink.fade(large ? .68f : .94f));
    d.ring(p, r, 2, tint.fade(.55f));
    d.ring(p, r - 6, large ? 5 : 4, 0x2c4058);
    d.ring(p, r - 6, large ? 5 : 4, tint, game.dashCharge());
    for (int i : {-1, 0, 1})
        arrow(d, p + Vec{(large ? 15.f : 10.f) * i, large ? -13.f : -9.f}, large ? 16 : 10, tint);
    d.text(ready ? "DASH" : fmt("%d.%d", tenths / 10, tenths % 10),
           p.x, p.y + (large ? 22 : 11), large ? 21 : 15, ready ? gold : white, Heavy, Center);
}
void View::hud() {
    auto& s = game.stats;
    float hull = game.hp / float(game.maxHp);
    Ink bar = hull > .38f ? Ink(0xff4942) : red;
    // Portrait, hull and XP
    d.cut(17, 17, 306, 74, 10, Ink(0x060d20, .89f));
    d.cut(16, 16, 70, 76, 8, red);
    d.block(19, 18, 65, 72, ink);
    int expression = game.hurt > 0 || hull < .28f             ? 3
                     : game.boss()                            ? 2
                     : game.chainTtl > 0 && s.chain % 100 < 6 ? 1
                                                              : 0;
    d.sprite(portrait(expression), {51.5f, 54}, 65, 72);
    d.text("NIGHTFIRE", 98, 34, 19, white, Heavy, Left, 1);
    d.text(fmt("LV.%02d", s.level), 308, 34, 16, gold, Mono, Right);
    d.block(99, 51, 207, 12, Ink(0x532335));
    d.gradient(99, 51, 207 * hull, 12, Ink(0xff9365), bar);
    for (int i = 1; i < 10; ++i)
        d.block(98 + 20.7f * i, 51, 1.4f, 12, Ink(0x351130, .63f));
    if (game.shield > 0)
        d.block(99, 48, 207 * game.shield / 36.f, 3, ice);
    d.text("XP", 98, 77, 12, aqua, Mono);
    d.block(125, 74, 181, 6, 0x173750);
    d.block(125, 74, 181 * sat(s.xp / float(game.required())), 6, aqua);
    // Clock at top centre
    d.cut(531, 0, 217, 70, 12, Ink(0x060a1c, .88f));
    d.block(550, 67, 180, 2, accent);
    d.text(clockText(game.seconds()), 640, 25, 35, white, Heavy, Center, .1f);
    if (game.bloodMoon)
        d.text(fmt("BLOOD MOON / %02d", game.waveNo()), 640, 54, 13, 0xff7691, Mono, Center, 1.55f);
    else
        d.text(fmt("WAVE %02d", game.waveNo()), 640, 54, 13, accent, Mono, Center, 2.8f);
    // Readouts at the upper right
    d.cut(1036, 17, 226, 74, 10, Ink(0x060d20, .89f));
    d.text("KILLS", 1053, 39, 13, muted, Mono, Left, 1);
    d.text(grouped(s.kills), 1244, 37, 25, white, Heavy, Right);
    d.block(1053, 56, 190, 1, Ink(0x506584, .53f));
    d.text("SCORE", 1053, 73, 12, gold, Mono, Left, 1);
    d.text(grouped(s.score), 1243, 73, 16, gold, Mono, Right, .5f);
    if (auto* b = game.boss()) {
        float ratio = b->kind == ender ? 1 : float(b->hp) / b->total;
        Ink c = b->spec().color;
        d.offset(559.f);
        d.cut(414, 85, 452, 43, 8, Ink(0x070b1c, .89f));
        d.text(upper(b->spec().name), 429, 101, 16, white, Heavy, Left, .86f, 261);
        d.text(b->kind == ender ? fmt("IMMORTAL  %02ds", game.reaperLeft())
                                : fmt("%d%%", int(std::ceil(ratio * 100))),
               849, 101, 14, c, Mono, Right);
        d.block(429, 114, 422, 6, 0x362036);
        d.block(429, 114, 422 * ratio, 6, c);
        d.offset(0);
    }
    for (int i = 0; i < bays; ++i) {
        Vec p = {43.f + 50 * i, 673};
        if (i >= game.slotCount) {
            d.cut(p.x - 22, p.y - 22, 44, 44, 5, Ink(0x071128, .76f));
            d.diamond(p, 3, Ink(0x66819c, .48f));
        } else {
            int w = game.slots[i];
            badge(w, game.mounts[w].rank, p, 1);
        }
    }
    d.cut(1020, 646, 244, 51, 7, Ink(0x060d20, .81f));
    d.text(upper(districts[game.sector()]), 1247, 662, 16, accent, Heavy, Right, 1.05f);
    d.text(playLabel(), 1040, 681, 12, aqua, Mono, Left, .63f);
    d.text(fmt("RESCUED %02d", s.saved), 1246, 681, 13, white, Mono, Right, .72f);
    d.sprite(fanSprite(0), {1138, 680}, 24, 24);
    if (!ui.touch || ui.pad.active)
        dashGauge({960, 660}, false);
    int index = 0;
    for (auto& note : game.toasts) {
        float y = (ui.touch && !ui.pad.active ? 227.f : 625.f) - 27 * index++;
        float a = sat(note.ttl * .106f);
        float w = d.measure(note.text, 14, Bold) + 25;
        d.cut(20, y - 12, w, 24, 4, Ink(0x071024, .78f * a));
        d.block(20, y - 7, 2, 16, Ink(note.color, a));
        d.text(note.text, 32, y, 14, Ink(note.color, a));
    }
    if (game.bannerTtl > 0) {
        float a = min(sat(game.bannerTtl / 25.f), sat((game.bannerDuration - game.bannerTtl) / 16.f));
        float y = (125) - 13 * (1 - a);
        Ink color = Ink(game.bannerColor, a);
        string label = upper(game.banner);
        float w = clamp(d.measure(label, 31, Heavy, 2.5f) + 88, 350.f, 568.f);
        d.cut(640 - w * .5f, y - 32, w, 68, 12, Ink(0x050b20, .83f * a), 8);
        d.glow({640, y + 35}, w * .49f, color.fade(.45f), .076f);
        d.block(640 - w * .5f + 17, y - 32, w - 31, 2, color);
        if (auto* boss = game.boss(); boss && boss->age <= 240) {
            for (int side : {-1, 1})
                for (int j = 0; j < 4; ++j) {
                    float u = .52f + .43f * std::sin(6 * t + j * .82f);
                    Vec p{640 + side * (w * .5f + 16 + 15 * j + 38 * (1 - a)), y};
                    arrow(d, p, -side * 17, color.fade(u));
                }
        }
        d.text(label, 640, y - 8, 31, white.fade(a), Heavy, Center, 2.5f, w - 20);
        d.text(upper(game.bannerSub), 640, y + 19, 13, color, Mono, Center, 1.4f, w - 20);
    }
    warnings();
}
} // namespace mf

namespace mf {
void View::draft() {
    float elapsed = (choiceTime - game.timer) * step;
    d.block(0, 0, width, height, Ink(0x01061d, .77f));
    d.gradient(0, 0, width, 340, Ink(0x041022, .87f), Ink(0x09132b, 0));
    d.glow({640, 104}, 584, Ink(0x2c98f5, .27f), .41f);
    d.text(fmt("NIGHTFIRE   /   LEVEL %02d", game.stats.level), 640, 63, 17, aqua, Mono, Center, 3.2f);
    d.text("WEAPONS ONLINE", 640, 114, 52, white, Heavy, Center, 1);
    for (int side : {-1, 1}) {
        for (int i = 0; i < 3; ++i) {
            auto c = side < 0 ? -1 : 1;
            arrow(d, {640.f + side * (282.f + 18 * i), 112}, -c * 14, gold.fade(1 - i * .24f));
        }
    }
    int selected = game.choice;
    for (int i = 0; i < 3; ++i) {
        auto [x, y, w, h] = cardBox(i);
        auto [id, rank] = game.cards[i];
        auto& weapon = blueprints[id];
        auto& spec = upgrade(id, rank);
        bool on = selected == i;
        Ink col = weapon.color;
        float mid = x + w * .5f;
        float slide = 1 - smooth((elapsed - .044f * i) / .24f);
        y += slide * 68;
        if (on)
            y -= 9;
        if (on)
            d.glow({mid, y + h * .52f}, 355, col.fade(.43f));
        d.cut(x - 2, y - 2, w + 4, h + 5, 16, on ? gold : Ink(0x46577a));
        d.cut(x, y, w, h, 15, Ink(0x070f22, .98f));
        d.gradient(x + 4, y + 23, w - 8, 153, col.fade(.19f), col.fade(0));
        d.block(x + 17, y, w - 34, 4, col);
        d.text(fmt("0%d", i + 1), x + 20, y + 24, 13, muted, Mono, Left, 1);
        d.text(rank == 1   ? "NEW WEAPON"
               : rank > 6  ? "AUGMENT"
               : rank == 6 ? "OVERDRIVE"
               : rank == 5 ? "ULTIMATE"
                           : "UPGRADE",
               x + w - 19, y + 24, 13, col, Mono, Right, 1.6f);
        auto p = Vec{mid, y + 110 + std::sin(real * 3.1f + id) * 3};
        d.glow(p, 153, col.fade(.42f));
        d.ring(p, 65, 1, col.fade(.34f), .8f, real * .43f);
        d.ring(p, 71, 2, col.fade(.21f), .42f, -real * .65f);
        for (int j = 0; j < 7; ++j) {
            Vec q = p + polar(j * tau / 7 + real * .47f, 82 + (j % 3) * 7);
            d.diamond(q, 2, col.fade(.6f));
        }
        d.sprite(weaponSprite(id), p, 124, 124, std::sin(real * 2 + id) * .068f);
        d.text(upper(weapon.name), mid, y + 204, 26, white, Heavy, Center, .55f, w - 24);
        d.text(fmt("MK %02d  /  %s", rank, upper(spec.name).c_str()), mid, y + 237, 15, col, Mono, Center,
               .95f, w - 28);
        d.wrapped(spec.description, mid, y + 273, 16.5f, 23, w - 42, Ink(0xc5d6ea), Bold, Center);
        if (on || (ui.touch && !ui.pad.active)) {
            d.cut(x + 8, y + h - 40, w - 16, 33, 7, gold);
            d.text(ui.pad.active ? fmt("%s   EQUIP", ui.pad.accept) : selectedLabel(), mid, y + h - 24, 15, ink, Heavy, Center, 1.16f);
        } else if (!ui.pad.active) {
            d.text(fmt("[%d]  SELECT", i + 1), mid, y + h - 23, 13, muted, Mono, Center, 1);
        }
    }
    const auto box = rerollPad;
    const bool active = game.rerolls > 0;
    const Ink edge = active ? aqua : muted;
    d.cut(box.x, box.y, box.w, box.h, 11, edge.fade(active ? 1 : .45f));
    d.cut(box.x + 2, box.y + 2, box.w - 4, box.h - 4, 10, Ink(active ? 0x103344 : 0x10192e));
    const int limit = rerollLimit(game.profile.marks);
    const string label = limit ? fmt("REROLL    %d / %d", game.rerolls, limit)
                               : fmt("REROLL AT %d CINDERS", rerollCosts.front());
    d.text(label, box.mid().x, box.mid().y, limit ? 21 : 17, edge, Heavy, Center, 1);
    cardHint();
}
void View::report() {
    auto& s = game.stats;
    auto& p = game.profile;
    d.block(0, 0, width, height, Ink(0x02071c, .83f));
    d.glow({373, 275}, 492, (s.crowned ? gold : red).fade(.23f));
    d.sprite(portrait(s.crowned ? 1 : 3), {264, 349}, 338, 395);
    d.gradient(94, 399, 340, 150, Ink(0x050a1c, 0), Ink(0x050a1c));
    d.text(fmt("SORTIE %03d   /   DEBRIEF", p.runs), 78, 70, 15, ice, Mono, Left, 2.44f);
    d.text(s.crowned ? "CROWN DOWN" : "SIGNAL LOST", 73, 120, 46, s.crowned ? gold : red, Heavy, Left, .68f,
           375);
    d.text("NIGHTFIRE", 262, 508, 40, white, Heavy, Center, 2.37f);
    d.text(string("FELL TO ") + upper(game.fate), 262, 553, 15, muted, Mono, Center, .64f, 372);
    d.cut(486, 64, 720, 495, 18, Ink(0x0b1631, .96f));
    d.block(501, 65, 689, 3, s.crowned ? gold : red);
    d.text("FINAL SCORE", 526, 112, 16, gold, Mono, Left, 2.5f);
    d.text(grouped(s.score), 520, 175, 67, white, Heavy, Left, .66f, 430);
    if (s.score > s.prevBest) {
        d.cut(971, 131, 181, 37, 8, gold, 7);
        d.text("NEW RECORD", 1065, 149, 17, ink, Heavy, Center, 1.25f);
    }
    d.block(524, 224, 639, 1, Ink(0x4a6283, .62f));
    array<const char*, 6> names = {"TIME", "MOTHS DOWN", "MOTHMEN", "LEVEL", "RESCUED", "BEST CHAIN"};
    array<string, 6> values = {clockText(game.seconds()), grouped(s.kills),        std::to_string(s.bosses),
                               std::to_string(s.level),   std::to_string(s.saved), grouped(s.bestChain)};
    for (int i = 0; i < 6; ++i) {
        float x = 526.f + i % 3 * 216, y = 253.f + i / 3 * 81;
        d.text(names[i], x, y, 13, muted, Mono, Left, 1.5f);
        d.text(values[i], x, y + 33, 28, white, Heavy);
    }
    d.block(524, 386, 639, 1, Ink(0x4a6283, .62f));
    d.text(fmt("+%d   CINDERS", s.awards), 526, 417, 18, gold, Heavy, Left, 1.5f);
    if (game.bloodMoon)
        d.text("BLOOD MOON +25%", 851, 418, 15, 0xff7691, Mono, Center, 1.2f);
    d.text(fmt("BANK  %d", p.marks), 1161, 418, 15, muted, Mono, Right, 1);
    if (p.rank() > s.prevRank) {
        int index =
            s.prevRank + max(0, resultsTime - game.timer - finaleTicks) / (hz * 3) % (p.rank() - s.prevRank);
        auto& next = research[index];
        if (next.weapon >= 0)
            d.sprite(weaponSprite(next.weapon), {560, 485}, 69, 69);
        else
            d.sprite(fanSprite(31), {560, 485}, 62, 62);
        d.text(string("UNLOCKED   /   ") + upper(next.name), 612, 472, 20, aqua, Heavy, Left, 1, 555);
        d.text(next.desc, 612, 507, 16, white, Bold);
    } else {
        d.text("LOADOUT", 526, 489, 15, aqua, Mono, Left, 1.4f);
        for (int i = 0; i < game.slotCount; ++i) {
            auto w = game.slots[i];
            badge(w, game.mounts[w].rank, {690.f + i * 75, 489}, 1.31f);
        }
    }
    if (rerollLimit(p.marks) > rerollLimit(p.marks - s.awards))
        d.text(fmt("REROLL UNLOCKED    /    %d PER RUN", rerollLimit(p.marks)),
               526, 562, 18, gold, Heavy, Left, 1);
    d.block(80, 598, 1120, 2, Ink(0x2d3a51));
    reportHint();
}
void View::hangar() {
    auto& p = game.profile;
    int w = ui.hangar;
    auto& spec = blueprints[w];
    Ink col = spec.color;
    d.text("ARMORY", 62, 87, 54, white, Heavy, Left, 2.33f);
    d.text(fmt("%02d OF %02d WEAPONS ONLINE", p.unlocked(), int(weaponCount)), 65, 139, 15, aqua, Mono, Left,
           2.1f);
    for (int i = 0; i < weaponCount; ++i) {
        auto [x, y, b, h] = armoryBox(i);
        Ink c = blueprints[i].color;
        bool locked = i >= p.unlocked();
        d.cut(x - 2, y - 2, b + 4, h + 4, 9, i == w ? gold : Ink(0x304566));
        d.cut(x, y, b, h, 8, Ink(0x0b162c));
        d.glow({x + b * .5f, y + h * .46f}, 75, c.fade(locked ? .05f : .24f));
        d.sprite(weaponSprite(i), {x + b * .5f, y + h * .45f}, 81, 81, 0,
                 locked ? Ink(0x717194, .62f) : Ink());
        d.text(locked             ? "LOCKED"
               : p.mastery[i] > 0 ? fmt("BEST %02d", p.mastery[i])
                                  : "READY",
               x + b * .5f, y + h - 11, 12, locked ? muted : c, Mono, Center, 1);
    }
    d.text("RESEARCH   /   CINDERS", 62, 459, 14, muted, Mono, Left, 1.8f);
    d.text(grouped(p.marks), 682, 459, 23, gold, Heavy, Right);
    for (int i = 0; i < 10; ++i) {
        float x = 63.f + 62.5f * i;
        d.cut(x, 490, 56, 11, 3, Ink(i < p.rank() ? 0xffb43e : 0x2d4060));
    }
    if (p.rank() < 10) {
        auto& next = research[p.rank()];
        d.text(fmt("NEXT   %s", upper(next.name).c_str()), 62, 539, 20, white, Heavy);
        d.text(fmt("%d TO GO", next.cost - p.marks), 681, 539, 15, aqua, Mono, Right);
        d.text(next.desc, 63, 575, 17, muted);
    } else
        d.text("All research complete", 63, 542, 20, gold, Heavy);
    const int rolls = rerollLimit(p.marks);
    d.text(fmt("REROLLS PER RUN    %d / 3", rolls), 63, 613, 16, aqua, Mono, Left, .65f);
    if (rolls < int(rerollCosts.size()))
        d.text(fmt("NEXT AT %d CINDERS", rerollCosts[rolls]), 681, 613, 15, gold, Mono, Right);
    d.cut(739, 68, 482, 538, 17, Ink(0x0b162e, .92f));
    d.glow({983, 170}, 217, col.fade(.38f));
    d.sprite(weaponSprite(w), {981, 166}, 181, 181, std::sin(real * 3) * .055f);
    d.text(upper(spec.name), 981, 268, 31, white, Heavy, Center, .88f, 438);
    d.text(spec.tag, 981, 304, 14, col, Mono, Center, 2.3f);
    for (int r = 1; r <= 6; ++r) {
        float y = 350.f + 43 * (r - 1);
        d.text(fmt("%02d", r), 765, y, 15, col, Mono);
        d.text(upgrade(w, r).description, 804, y, 15, r == 6 ? gold : white, Bold, Left, 0, 397);
    }
    libraryHint();
}
void View::fieldGuide() {
    d.text("FIELD GUIDE", 62, 87, 54, white, Heavy, Left, 2);
    d.text("THREAT RECOGNITION   /   18 CONTACTS", 65, 139, 15, aqua, Mono, Left, 2);
    int k = ui.guide;
    auto& targetSpec = species[k];
    Ink c = targetSpec.color;
    for (int i = 0; i < enemyKinds; ++i) {
        auto b = guideBox(i);
        d.cut(b.x - 2, b.y - 2, b.w + 4, b.h + 4, 9, i == k ? gold : Ink(0x334966));
        d.cut(b.x, b.y, b.w, b.h, 8, Ink(0x0a142c));
        d.text(fmt("%02d", i + 1), b.x + 10, b.y + 14, 11, muted, Mono);
        if (game.profile.discovered & (1u << i))
            d.diamond({b.x + 81, b.y + 14}, 3, aqua);
        d.glow(b.mid(), 61, Ink(species[i].color, .17f));
        d.sprite(mothSprite(i), b.mid() + Vec{0, 5}, 83, 60);
        d.text(i >= swarmKinds ? "BOSS" : "MOTH", b.mid().x, b.y + 99, 11, i >= swarmKinds ? gold : muted,
               Mono, Center, .8f);
    }
    d.cut(739, 68, 482, 538, 17, Ink(0x0a132c, .96f));
    d.glow({979, 254}, 246, c.fade(.49f));
    d.sprite(mothSprite(k), {981, 248 + std::sin(real * 2.6f) * 8}, 364 + std::cos(real * 3) * 7,
             k >= 15 ? 282 : 244);
    d.text(upper(targetSpec.name), 981, 415, 31, white, Heavy, Center, .73f, 442);
    d.text(k == ender        ? "IMMORTAL"
           : k == sovereign  ? "SOVEREIGN"
           : k >= swarmKinds ? "CRYPTID"
                             : "SWARM",
           981, 455, 14, c, Mono, Center, 2.2f);
    d.wrapped(targetSpec.notes, 981, 510, 18, 26, 406, white, Bold, Center);
    libraryHint();
}
void View::settingRow(int i, string_view label, string_view status) {
    bool on = i == ui.setting;
    float y = 216.f + i * 54;
    d.cut(400, y - 23, 480, 46, 7, on ? gold : Ink(0x14203c));
    d.text(label, 422, y, 18, on ? ink : white, Heavy, Left, .61f);
    d.text(status, 860, y, 15, on ? ink : ice, Mono, Right, 1.1f);
}
void View::touchControls() {
    const Vec pause = pausePad.mid();
    d.cut(pausePad.x, pausePad.y, pausePad.w, pausePad.h, 12, ink.fade(.83f));
    for (float x : {-12.f, 4.f})
        d.block(pause.x + x, pause.y - 14, 8, 28, aqua);
    if (game.page != Page::Combat)
        return;

    const Vec move = ui.stickCenter();
    d.disk(move, 82, ink.fade(.46f));
    d.ring(move, 82, 3, aqua.fade(.65f));
    for (int i = 0; i < 4; ++i)
        d.ring(move, 75, 4, aqua.fade(.83f), .045f, i * pi / 2 - .14f);
    const Vec knob = move + ui.stick;
    d.disk(knob, 35, aqua.fade(ui.steering ? .6f : .22f));
    d.ring(knob, 35, 3, white.fade(.85f));
    if (!ui.steering)
        d.text("MOVE", move.x, move.y, 17, white, Heavy, Center);

    dashGauge(ui.dashCenter(), true);
}
void View::overlay() {
    if (ui.touch && !ui.pad.active && !ui.paused && game.assist.phase != RescuePhase::Banner && (game.page == Page::Combat || game.page == Page::Choice))
        touchControls();
    if (ui.paused) {
        d.block(0, 0, width, height, Ink(0x020618, .74f));
        d.cut(367, 87, 546, 551, 18, Ink(0x070f24, .96f));
        d.text(game.page == Page::Title ? "OPTIONS" : "HOLD FIRE", 641, 142, 36, white, Heavy, Center, 1.7f);
        settingRow(0, game.page == Page::Title && ui.touch ? "Back" : "Resume", ui.pad.active ? ui.pad.pause : ui.touch ? "TAP" : "ESC");
        if (ui.touch)
            settingRow(1, " -       Volume", fmt("+        %d%%", ui.volume));
        else
            settingRow(1, "Master volume", ui.muted ? "MUTED" : fmt("%d%%", ui.volume));
        soundSetting();
        settingRow(3, "Light effects", ui.reduced ? "REDUCED" : "FULL");
        playSetting();
        if (ui.touch) {
            settingRow(5, "Performance stats", ui.showStats ? "ON" : "OFF");
            settingRow(6, game.page == Page::Title ? "Exit game" : "Return to title",
                       ui.confirm > 0 ? "CONFIRM" : ui.pad.active ? ui.pad.accept : "TAP");
            d.text(ui.pad.active ? "L MOVE   /   R AIM   /   TRIGGER DASH" : "Drag to move. Tap DASH while moving.",
                   640, 598, 18, aqua, Bold, Center);
        } else {
            settingRow(5, "Fullscreen", ui.pad.active ? ui.pad.accept : "F11");
            settingRow(6, "Exit game", ui.confirm > 0 ? "CONFIRM" : ui.pad.active ? ui.pad.accept : "ENTER");
            d.text(ui.pad.active ? "L MOVE   /   R AIM   /   TRIGGER DASH" : "WASD  /  MOVE      SPACE  /  DASH",
                   640, 598, 13, muted, Mono, Center, 1.26f);
        }
    } else if (ui.activity > 0) {
        d.cut(458, 637, 364, 42, 6, Ink(0x070f22, .95f));
        d.text(fmt("%s    /    %s", modeLabel(),
                   ui.muted ? "MUTED" : fmt("VOLUME %d%%", ui.volume).c_str()),
               640, 658, 14, white, Mono, Center, 1.4f);
    }
    if (ui.saveWarning &&
        (game.page == Page::Title || game.page == Page::Results || ui.paused)) {
        d.cut(393, 13, 494, 35, 7, Ink(0x220814, .95f));
        d.text("CAMPAIGN UNAVAILABLE   /   PROGRESS IN MEMORY", 640, 30, 14, 0xff97a7, Mono, Center, 1.25f);
    }
    if (ui.showStats) {
        d.block(465, 695, 350, 24, Ink(0x090d19, .92f));
        d.text(fmt("%3.0f FPS   %4.1f ms   %zu MOBS   %zu FX", ui.fps, ui.cost, game.mobs.size(),
                   game.fx.size()),
               640, 707, 13, aqua, Mono, Center);
    }
}
} // namespace mf
