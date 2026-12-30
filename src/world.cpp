// SPDX-License-Identifier: MPL-2.0
#include "view.hpp"
#include <cctype>

namespace mf {
namespace {
constexpr float deckW = 846, deckH = 558;
}
View::View(Draw& draw, const Game& state, const Options& opt, int frames)
    : d(draw), game(state), ui(opt), frame(frames), t(state.tick * step), real(frames * step),
      cam(state.pos + state.framing - center), accent(ambientColors[state.sector()]) {
    d.intensity = ui.reduced ? .45f : 1.f;
    if (game.bloodMoon && game.tick < sunTick)
        accent = blend(accent, Ink(0xff4160), game.moonAge() >= 0 ? .83f : .19f);
    if (game.finalAge >= 0)
        accent = blend(accent, Ink(0xff3a8d), smooth(game.finalAge / 130.f));
    if (!ui.reduced && game.shock > 0) {
        cam += Vec{noise(game.tick * 17) - .5f, noise(game.tick * 71) - .5f} * (.43f * game.shock);
    }
    cam.x = std::round(cam.x);
    cam.y = std::round(cam.y);
}
void View::render(const Screen& screen) {
    d.start();
    bool play = game.page == Page::Combat || game.page == Page::Choice || game.page == Page::Results;
    if (play)
        scene();
    else
        titleArt();
    d.composite(screen, play ? .50f : .17f, game.page == Page::Combat ? game.hurt / 24.f : 0.f,
                play ? .34f : .24f);
    switch (game.page) {
        case Page::Combat:
            hud();
            assistOverlay();
            break;
        case Page::Choice:
            draft();
            break;
        case Page::Title:
            title();
            break;
        case Page::Results: {
            int age = resultsTime - game.timer;
            if (age < finaleTicks) {
                float iris = smooth((age - 26) / 38.f);
                d.block(0, 0, width, height, Ink(0x02071c, .83f * iris));
            } else {
                report();
                float fade = 1.f - smooth((age - finaleTicks) / 14.f);
                d.block(0, 0, width, height, Ink(0x02071c, .78f * fade));
            }
            break;
        }
        case Page::Hangar:
            hangar();
            break;
        case Page::Assists:
            assistMenu();
            break;
        case Page::FieldGuide:
            fieldGuide();
            break;
    }
    overlay();
    d.finish();
}
void View::light(Vec p, float rad, Ink c) {
    if (!inView(p, rad))
        return;
    d.glow(p, rad, c, .75f);
    if (lampCount < int(lamps.size()))
        lamps[lampCount++] = {p, rad, c};
}
Vec View::cast(Vec p, float strength) const {
    Vec v{.18f + .27f * std::cos(t * .64f), .43f};
    for (int i = 0; i < lampCount; ++i) {
        auto& l = lamps[i];
        Vec delta = p - l.pos;
        if (delta.sq() > sqr(l.size))
            continue;
        float distance = max(2.f, delta.len());
        v += delta * (l.tint.a * 2.4f * sqr(1 - distance / l.size) / distance);
    }
    return v.limit(1.3f) * strength;
}
void View::sparkle(Vec p, float size, Ink c) {
    d.glow(p, size * 1.86f, c.fade(.62f));
    d.diamond(p, size, c, .09f, .8f);
    d.diamond(p, size * .09f, c, 6.7f, .8f);
    d.diamond(p, size * .2f, white.fade(c.a), 1, .8f);
}
void View::target(Vec p, float r, Ink c, float angle) {
    d.ring(p, r, 1.5f, c.fade(.74f), 1, 0, 1, .3f);
    for (int j = 0; j < 4; ++j) {
        float a = angle + pi * .5f * j;
        d.ring(p, r + 4, 3, c, .108f, a - .34f, 1, .25f, 54);
        auto v = polar(a);
        d.line(p + v * (r - 6), p + v * (r + 11), 2, c, .5f);
    }
    d.diamond(p, 3.5f, c, 1, .55f);
}
void View::scenery(int i, int j, Vec a, float w, float h, u32 key) {
    float x = a.x, y = a.y;
    float clock = t * 1.76f + key % 101;
    bool vertical = (key & 3u) == 0 || game.sector() == 1;
    bool rad = (key & 6u) == 4;
    Ink lightColor = blend(accent, red, (key & 1) ? .16f : 0.f);
    Ink col = lightColor.fade(.52f);
    // The clear trenches give the city a separate, slower parallax plane.
    float gapX = (i % 3 == 0 ? 166.f : 58.f);
    float gapY = (j % 2 != 0 ? 92.f : 44.f);
    if (game.sector() == 1)
        gapX += 49;
    if (game.sector() == 2)
        gapY += 45;
    if (game.sector() == 3) {
        gapY = 32;
        gapX = 45;
    }
    if (game.sector() == 4)
        gapY += 56;
    if (game.sector() == 5) {
        gapX += 68;
        gapY += 43;
    }
    // Transparent sections are on the same plane as the steel deck.
    // Pulse the glass circuit under the pilot as she runs over a gap.
    auto pane = [&](float left, float top, float ww, float hh) {
        d.block(left, top, ww, hh, Ink(0x0b2141, .21f));
        for (float gx = left + 14; gx < left + ww; gx += 38) {
            d.block(gx, top, 1, hh, lightColor.fade(.093f), .46f);
        }
        for (float gy = top + 14; gy < top + hh; gy += 38) {
            d.block(left, gy, ww, 1, lightColor.fade(.093f), .46f);
            for (float gx = left + 14; gx < left + ww; gx += 38) {
                Vec pt{gx, gy};
                Vec diff = pt - at(game.pos) - Vec{0, 32};
                float energy = sat(1.f - diff.sq() / sqr(142));
                if (energy > .02f) {
                    d.diamond(pt, 2.2f + energy * 2.4f, lightColor.fade(.53f * energy), 1, .65f);
                    d.glow(pt, 37, lightColor.fade(energy * .29f));
                    d.ring(pt, 19, 1.4f, lightColor.fade(.27f * energy), 1, 0, 1, .3f, 4);
                }
            }
        }
    };
    pane(x + w - gapX, y, gapX, h);
    pane(x, y + h - gapY, w - gapX, gapY);
    w -= gapX;
    h -= gapY;
    auto steel = Ink(0x29334b);
    d.block(x - 6, y + 8, w + 12, h + 16, 0x050a19);
    for (int k = 0; k < 3; ++k)
        d.block(x + 3, y + h + 3 + k * 6, w - 6, 3, Ink(0x141c33));
    for (float k = 21; k < w - 34; k += 65) {
        d.block(x + k, y + h + 9, 32, 4, col, .55f);
        d.glow({x + k + 12, y + h + 9}, 32, col.fade(.38f), .72f);
    }
    d.block(x - 4, y - 4, w + 8, h + 8, steel);
    d.block(x - 2, y - 2, w + 4, h + 4, 0x050918);
    int sector = game.sector();
    auto tile = [&](int id, float opacity) {
        Sprite floor{
            Deck,
            {(key & 1) ? 1.f : 0.f, (key & 2) ? 1.f : 0.f, (key & 1) ? -1.f : 1.f, (key & 2) ? -1.f : 1.f}};
        if (id > 0 && id < 5) {
            int k = id - 1;
            floor = {Sectors, {(k % 2) * .5f + .002f, (k / 2) * .5f + .002f, .496f, .496f}};
        }
        if (id == 5)
            floor = {Crown};
        auto tint = blend(Ink(0xb9c9ea), accent, id == 5 ? .32f : .21f);
        if (id == 3)
            tint = tint.lit(.96f);
        if (game.finalAge >= 0)
            tint = blend(tint, Ink(0x996abe), smooth(game.finalAge / 105.f));
        d.sprite(floor, {x + w * .5f, y + h * .5f}, w, h, 0, tint.fade(opacity));
    };
    float arrive = smooth((game.tick - 300 * hz * sector) / 95.f);
    if (sector > 0 && arrive < 1)
        tile(sector - 1, 1);
    tile(sector, sector == 0 ? 1.f : arrive);
    for (float dx : {0.f, w - 12}) {
        d.block(x + dx, y, 12, h, Ink(0x070b16, .96f));
        d.block(x + dx + 3, y, 1, h, steel);
        for (float k = 20; k < h - 48; k += 51) {
            auto stripe = lightColor.fade(.52f + .31f * std::sin(t * 3 + k));
            d.block(x + dx + 6, y + k, 3, 36, stripe, .6f);
            d.glow({x + dx + 7, y + k + 18}, 34, stripe.fade(.24f), 1.45f);
        }
    }
    for (float dy : {5.f, h - 5}) {
        d.block(x + 15, y + dy, w - 30, 2, Ink(0x506788, .52f));
        for (float k = 14; k < w - 36; k += 141) {
            d.block(x + k, y + dy, 32, 2, col, .8f);
            d.glow({x + k + 16, y + dy}, 46, col.fade(.48f), .5f);
        }
    }
    float mid = x + w * .48f, top = y + h * .47f;
    if (sector == 5) {
        Vec p{x + w * .5f, y + h * .5f};
        for (int k = 0; k < 20; ++k) {
            float ang = t * .094f + tau * k / 20;
            Vec r = polar(ang, w * .392f);
            r.y *= h / w;
            Vec prev = polar(ang - .025f, w * .374f);
            prev.y *= h / w;
            Vec next = polar(ang + .025f, w * .374f);
            next.y *= h / w;
            d.tri(p + r, p + prev, p + next, col.fade(.59f), .44f);
        }
        d.ring(p, w * .419f, 2, col.fade(.42f), .41f, t * .18f, h / w, .4f);
        d.ring(p, w * .419f, 2, col.fade(.42f), .41f, t * .18f + pi, h / w, .4f);
        d.glow(p, w * .44f, col.fade(.23f), h / w);
        return;
    } else if (sector == 1) {
        for (float dx : {w * .313f, w * .686f}) {
            float u = wrap(t * .65f + i + j * .26f, 1.f);
            Vec point{x + dx, y + h * (1 - u)};
            d.glow(point, 89, accent.fade(.35f), 1.75f);
            d.line(point, point + Vec{0, 36}, 3, ice.fade(.58f), .54f);
        }
    } else if (sector == 2) {
        for (int k = 0; k < 6; ++k) {
            Vec p{x + w * (.25f + noise(key + k) * .5f), y + h * (.14f + noise(key + k + 12) * .72f)};
            d.ring(p, 45 + 21 * noise(key + k * 2), 2, col.fade(.38f + .21f * std::sin(clock + k)), 1, pi / 2,
                   .75f, .32f, 6);
        }
    } else if (sector == 3) {
        for (float ky : {.23f, .75f}) {
            Vec p{x + w * .5f, y + h * ky};
            d.glow(p, 225, orange.fade(.17f + .08f * std::sin(t * 4.1f)), .43f);
            for (int k = 0; k < 10; ++k) {
                float heat = wrap(t * .76f + k * .71f, 1);
                Vec q = p + Vec{(noise(key + k * 56) - .5f) * w * .35f, -heat * 52 + heat * heat * 8};
                d.line(q, q + Vec{0, 4}, 1.5f, gold.fade(.68f * (1 - heat)), .76f);
            }
        }
    } else if (sector == 4) {
        Vec p{x + w * .5f, y + h * .5f};
        d.ring(p, w * .238f, 2.6f, col.fade(.6f), .34f, t * .64f, h / w, .5f);
        d.ring(p, w * .238f, 2.6f, col.fade(.6f), .34f, t * .64f + pi, h / w, .5f);
    } else if (rad) {
        d.ring({mid, top}, 144, 8, col.fade(.19f), 1, 0, .74f);
        d.ring({mid, top}, 131, 2, col.fade(.38f), 1, 0, .74f);
        for (int k = 0; k < 12; ++k)
            d.ring({mid, top}, 159, 6, col.fade(.5f), .032f, k * pi / 6 + .05f, .74f, .32f, 112);
        d.text(fmt("%02d", 1 + (key % 91)), mid, top, 75, col.fade(.24f), Heavy, Center);
    } else if (vertical) {
        for (float dx : {-79.f, 76.f}) {
            d.block(mid + dx, y, 12, h, Ink(0x090f1c, .82f));
            d.block(mid + dx + 3, y, 4, h, col.fade(.31f));
            for (int k = 0; k < 10; ++k)
                d.block(mid + dx + 5, y + h * k * .1f + 6, 2, 23, col, .76f);
        }
        for (float r = -1; r <= 1; ++r) {
            Vec e = {mid, top + 26 * r};
            d.line(e + Vec{-27, 14}, e, 6, col.fade(.39f));
            d.line(e + Vec{27, 14}, e, 6, col.fade(.39f));
        }
    } else {
        d.block(x + 22, top - 47, w - 44, 94, Ink(0x0c1528, .17f));
        for (float dy : {-48.f, 44.f}) {
            for (float k = 32; k < w - 44; k += 40)
                d.block(x + k, top + dy, 24, 3, col.fade(.49f));
        }
        d.text(fmt("G - %02d", 1 + key % 47), mid, top, 47, Ink(0xbac7df, .14f), Heavy, Center, 3);
    }
    for (int k = 0; k < 2; ++k) {
        auto code = hash32(key + u32(389 * k));
        int id = int(code % 8);
        float size = 88 + code % 24;
        Vec p = {x + (k ? w - 79 : 78), y + (code % 3 == 1 ? .75f : .23f) * h};
        if (!inView(p, 110))
            continue;
        d.disk(p + Vec{4, 20}, size * .53f, Ink(0x010715, .78f), .45f);
        float aa = sat(((p - at(game.pos)).len() - 26) / 100.f);
        d.sprite(propSprite(id), p, size, size * .89f, 0, Ink(0xa1a8c5, .39f + .43f * aa));
        if (id == 2 || id == 5)
            light(p, 128, Ink(0x00eaff, .21f + .07f * std::sin(clock)));
        if (id == 3 || id == 4 || id == 7)
            light(p - Vec{0, 14}, 106, Ink(0xff3329, .26f + .13f * std::sin(clock * 2)));
        if (id == 1) {
            for (int blade = 0; blade < 4; ++blade) {
                auto v = polar(t * 2 + pi * .5f * blade, size * .235f);
                v.y *= .69f;
                d.line(p, p + v, 4, Ink(0x8ca0bf, .2f));
            }
        }
    }
}
void View::ground() {
    Vec offset = {std::sin(cam.x * .00073f + t * .06f) * 125, std::cos(cam.y * .001f - t * .05f) * 76};
    d.sprite({City}, center - offset, 1560, 888, 0, blend(Ink(0x777695), accent, .13f));
    d.block(0, 0, width, height, Ink(0x080d25, .45f));
    int left = int(std::floor(cam.x / deckW)), top = int(std::floor(cam.y / deckH));
    for (int j = top - 1; j <= top + 2; ++j)
        for (int i = left - 1; i <= left + 2; ++i) {
            Vec a = at({i * deckW, j * deckH});
            if (a.x < -deckW - 40 || a.y < -deckH - 40 || a.x > width + 40 || a.y > height + 40)
                continue;
            u32 key = hash32(u32(i) * 295013u + u32(j) * 1717u + game.seed / 3u);
            scenery(i, j, a, deckW, deckH, key);
            // Thin lattice bridges and guiding tracks are inset flush with the glass.
            float x = a.x + deckW - 12, y = a.y + deckH - 9;
            d.block(x, a.y, 6, deckH, 0x11182c);
            d.block(x + 2, a.y, 2, deckH, accent.fade(.45f), .55f);
            d.block(a.x, y, deckW, 7, 0x0b1329);
            d.block(a.x, y + 3, deckW, 2, accent.fade(.5f), .6f);
            d.block(x - 8, y - 8, 22, 22, 0x263755);
            d.block(x - 6, y - 6, 18, 18, 0x050b18);
            d.diamond({x + 3, y + 3}, 6, accent.lit(1.4f));
            light({x + 3, y + 3}, 112, accent.fade(.26f));
        }
    if (game.bloodMoon)
        moon();
    const int lights = d.low ? 8 : 16;
    for (int i = 0; i < lights; ++i) {
        float angle = t * .4f + i * .798f;
        Vec q = {wrap(noise(i + 31) * 1680 - cam.x + std::cos(angle) * 76, 1680) - 200,
                 wrap(noise(i + 12) * 1040 - cam.y + std::sin(angle) * 54, 1040) - 160};
        d.glow(q, 252, (i % 3 == 0 ? Ink(0xff2266) : accent).fade(.055f), .8f);
    }
    light(at(game.pos) + Vec{-6, 10}, 178, Ink(0xf34339, .22f));
    for (auto& f : game.fx) {
        if (f.type != Effect::Blast && f.type != Effect::Warp && f.type != Effect::NovaRing)
            continue;
        float v = 1 - float(game.tick - f.start) / f.duration;
        light(at(f.p), min(361.f, 62 + 2 * f.size), Ink(f.color, v * .23f));
    }
    for (auto& s : game.shots)
        if (s.type == Shot::Missile || s.type == Shot::Fireball || s.type == Shot::Disc)
            light(at(s.p), s.type == Shot::Missile ? 130 : 85, Ink(s.color, .163f));
    for (auto& m : game.mobs)
        if (m.boss())
            light(at(m.p), 256, Ink(m.spec().color, .24f));
}
} // namespace mf

namespace mf {
void View::enemy(const Enemy& m, bool shadow) {
    auto sprite = mothSprite(m.kind);
    bool big = m.boss();
    float size = big ? (m.kind == ender ? 300.f : m.kind == sovereign ? 268.f : 222.f) : m.rad() * 3.78f;
    Vec p = at(m.p);
    if (!inView(p, size * .85f))
        return;
    float age = m.age * step;
    float a = age * (big ? 5.6f : 17 + m.id % 11) + m.phase;
    float f = .5f + .5f * std::sin(a);
    float h = size * (big ? (m.kind >= 15 ? .80f : .67f) : .67f);
    auto tint = Ink(m.spec().color);
    float lean = clamp(m.v.x / 620.f, -1.f, 1.f) * (big ? -.27f : -.8f);
    p.y += std::cos(a * .51f) * (big ? 6.f : 2.f);
    if (shadow) {
        Vec delta = cast(p, big ? 52 : 22);
        Vec groundPos = p + Vec{0, h * .38f + 10};
        auto sh = groundPos + delta;
        d.sprite({Light}, sh, size * 1.5f, h * .82f, 0, Ink(0x03050b, .88f));
        if (!d.low || big) {
            Vec x{size * .46f * (.72f + f * .28f), 0};
            Vec y = delta * .42f + Vec{0, h * .25f};
            d.quad(sh - x - y, sh + x - y, sh + x + y, sh - x + y, Ink(0x010414, .57f), sprite);
        }
        return;
    }
    float pulse = .63f + .37f * std::sin(a * .36f);
    d.glow(p, size * (big ? .82f : 1.04f), tint.fade(big ? .33f : .18f), .86f);
    if ((m.kind == 5 || m.kind == 12) && m.act > 0) {
        Vec end = p + m.aim * (big ? 339 : 218);
        d.line(p, end, 2.4f, Ink(0xff192d, .69f), .55f);
        for (int j = 0; j < 7; ++j) {
            Vec q = mix(p, end, wrap(t * 1.38f + j / 7.f, 1));
            d.diamond(q, 4, Ink(0xff9959, .86f));
        }
    }
    if (m.slow > 0)
        d.ring(p, size * .45f, 2, ice.fade(.6f), .84f, t * 3, .76f, .55f);
    if (m.kind == ender) {
        for (int j = 0; j < 10; ++j)
            d.ring(p, 153 + 11 * (j % 2), 3, tint.fade(.74f), .066f, j * tau / 10 + t * .57f, 1, .9f);
        d.ring(p, 136, 1.5f, white.fade(.55f), 1, 0, 1, .55f);
    }
    // Fold each wing around its own root. The thorax stays fixed while the
    // distal section changes span and sweeps back on the upstroke.
    Vec right = polar(lean), down = right.perp();
    float root = big ? .124f : .135f;
    auto uv = sprite.uv;
    auto wash = m.slow > 0 ? Ink(0x98ecff) : Ink();
    if (!big && m.kind == 9)
        wash.a = .75f + pulse * .24f;
    float flash = (m.flash / 6.f) * (big ? .15f : .5f) * d.intensity;
    float half = h * .5f;
    auto part = [&](float outer, float inner, Vec low, Vec high, Vec low2, Vec high2) {
        Sprite piece = {sprite.tex, {uv.x + (.5f + outer) * uv.w, uv.y, (inner - outer) * uv.w, uv.h}};
        d.quad(low, low2, high2, high, wash, piece, 0, flash);
    };
    Vec base = right * (size * root);
    part(-root, root, p - base - down * half, p - base + down * half, p + base - down * half,
         p + base + down * half);
    for (float side : {-1.f, 1.f}) {
        Vec joint = p + base * side;
        float open = big ? .79f + .21f * f : .59f + .41f * f;
        float lift = (big ? .11f : .21f) * std::cos(a) * h;
        Vec tip = joint + right * ((.5f - root) * side * size * open) + down * lift;
        Vec mid = mix(joint, tip, .56f) - down * ((1 - f) * size * .038f);
        Vec r = down * half;
        Vec m1 = r * (.96f + .04f * f), m2 = r * (.89f + .11f * f);
        float cut = mix(root, .5f, .56f);
        part(side * root, side * cut, joint - r, joint + r, mid - m1, mid + m1);
        part(side * cut, side * .5f, mid - m1, mid + m1, tip - m2, tip + m2);
    }
    if (big) {
        Vec head = p - down * (h * (m.kind < 15 ? .226f : .247f));
        for (int j : {-1, 1}) {
            Vec eye = head + right * (size * .02f * j);
            d.glow(eye, size * .067f, Ink(0xff1223, .68f + pulse * .29f));
            d.glow(eye, size * .11f, Ink(0xff183a, .40f), .11f);
        }
        if (game.finalAge < 0) {
            d.block(p.x - 54, p.y + h * .45f + 10, 108, 5, 0x090e20);
            d.block(p.x - 53, p.y + h * .45f + 11, 106 * sat(m.hp / m.total), 3, tint);
        }
    } else if (m.kind == 11 || m.kind == 3) {
        d.glow(p + Vec{0, h * .26f}, 11, red.fade(.78f));
    }
}
void View::pilot(Vec p) {
    float phase = t * 4;
    const int frameIndex = game.pilotFrame();
    const bool idle = frameIndex == idleFrame;
    float bounce = idle ? 0.f : std::sin(game.stride * pi * .5f);
    float face = idle || game.pose == 0 ? float(game.face) : 1.f;
    auto frameSprite = runner(frameIndex);
    Vec base = p + Vec{0, 32};
    Vec castDir = cast(base, 49);
    Vec side{face * 36, 0};
    d.sprite({Light}, base, 120, 40, 0, Ink(0x010514, .91f));
    Vec sh = base + castDir + Vec{0, 16};
    d.quad(sh - side, sh + side, base + side, base - side, Ink(0x00020c, .67f), frameSprite);
    d.ring(base, 39, 2, Ink(0xff4444, .8f), 1, 0, .33f, .5f);
    for (int j = 0; j < 3; ++j)
        d.ring(base, 43, 3, orange, .19f, phase + j * tau / 3, .34f, .55f);
    d.glow(base, 79, red.fade(.34f), .44f);
    for (auto& f : game.fx)
        if (f.type == Effect::Trail) {
            d.sprite(runner(int(f.size)), at(f.p), f.color ? -78 : 78, 78, 0,
                     aqua.fade(.54f * (1 - (game.tick - f.start) / float(f.duration))), .7f, .45f);
        }
    if (game.shield > 0) {
        d.ring(p, 45, 1.45f, ice.fade(.57f), 1, 0, 1, .58f, 12);
        for (int j = 0; j < 6; ++j)
            d.ring(p, 45, 2.4f, ice.fade(.77f), .06f, -phase + j * tau / 6, 1, .6f, 19);
        d.glow(p, 92, ice.fade(.13f));
    }
    auto origin = p + Vec{0, -3 + bounce * 1.3f};
    // Keep both boots planted. Only the heart light pulses at rest.
    float w = (idle ? 100.f : game.pose == 0 ? 83.f : 88.f) * face;
    float tilt = clamp(game.vel.x / 1600.f, -.16f, .16f);
    d.glow(origin, 87, red.fade(.4f));
    auto paint = [&](Vec p0, Ink tint, float wash) {
        if (frameIndex != 10) {
            d.sprite(frameSprite, p0, w, idle ? 91.f : 84.f, tilt, tint, wash);
            return;
        }
        // This front cel repeats a leading foot. Reflect only the stride below
        // the belt so the launcher stays in the same hand on the other step.
        Vec x = polar(tilt, w * .5f), y = polar(tilt + pi / 2, 42);
        Vec hip = y * .16f;
        auto [u, v, du, dv] = frameSprite.uv;
        d.quad(p0 - x - y, p0 + x - y, p0 + x + hip, p0 - x + hip, tint, {Turns, {u, v, du, dv * .58f}}, 0,
               wash);
        d.quad(p0 - x + hip, p0 + x + hip, p0 + x + y, p0 - x + y, tint,
               {Turns, {u + du, v + dv * .58f, -du, dv * .42f}}, 0, wash);
    };
    for (Vec off : array<Vec, 4>{Vec{-1.4f, 0}, {1.4f, 0}, {0, -1.4f}, {0, 1.4f}})
        paint(origin + off, Ink(0xffddaf, .92f), 1);
    paint(origin, {}, game.hurt > 0 ? .34f * (game.hurt / 24.f) : 0.f);
    if (idle && !ui.reduced)
        d.glow(origin + Vec{face * 3, -15}, 12, red.fade(.35f + .18f * std::sin(phase)));
    if (game.recoil > 3) {
        Vec gun = origin + (idle ? Vec{face * 24, -8}
                           : game.pose == 0 ? Vec{face * 32, -5}
                                            : Vec{game.pose == 1 ? 23.f : -23.f, -5});
        d.glow(gun, 44, Ink(0xff7823, .87f));
        d.sprite(blastSprite(0), gun, 42, 42, phase, Ink(0xffe294, .92f), 0, .4f);
    }
    if (game.dashCD > 0)
        d.ring(base, 49, 2, ice.fade(.73f), game.dashCharge(), pi, .38f, .6f, 72);
}
void View::prize(const Drop& drop) {
    Vec p = at(drop.p);
    if (!inView(p, 61))
        return;
    float pulse = t * 4 + drop.p.x;
    if (drop.type == Item::Crystal) {
        bool large = drop.count > 3;
        float r = large ? 6 : drop.count > 1 ? 4.1f : 3.3f;
        Ink c = large ? gold : drop.count > 1 ? Ink(0x85a8ff) : aqua;
        if (!large && !drop.magnet)
            c = c.fade(.72f);
        p.y += std::sin(pulse) * 1.6f;
        d.glow(p, r * 3.67f, c.fade(.43f));
        d.diamond(p, r + 1, Ink(0x05202f, .86f), 1.32f);
        d.diamond(p, r, c, 1.36f, .2f);
        d.tri(p - Vec{r * .65f, 0}, p, p - Vec{0, r}, white.fade(.95f), .5f);
        return;
    }
    if (drop.type == Item::Friend) {
        d.sprite({Light}, p + Vec{0, 21}, 85, 23, 0, 0x01040a);
        d.ring(p + Vec{0, 19}, 34, 2, gold, 1, 0, .39f, .45f);
        d.glow(p, 87, gold.fade(.43f));
        d.sprite(fanSprite((drop.age / 25) % 2 ? 30 : 31), p, 50, 50);
        float h = p.y - 43 + std::sin(t * 6) * 3;
        d.tri({p.x - 8, h}, {p.x + 8, h}, {p.x, h + 7}, gold);
        d.shadowText("SOS", p.x, h - 15, 14, gold, Mono, Center, 1.6f);
        return;
    }
    p.y += std::sin(pulse) * 3;
    Ink c = drop.type == Item::Med ? Ink(0x64ff98) : drop.type == Item::Shield ? ice : orange;
    d.glow(p, 61, c.fade(.66f));
    d.diamond(p, 18, c);
    d.diamond(p, 15, ink);
    if (drop.type == Item::Med) {
        d.block(p.x - 8, p.y - 2, 16, 4, c);
        d.block(p.x - 2, p.y - 8, 4, 16, c);
    } else if (drop.type == Item::Shield)
        d.ring(p, 8, 3, c, 1, pi * .5f, 1, 0, 6);
    else
        for (int j = 0; j < 3; ++j)
            d.ring(p, 8, 3, c, .23f, t * 5 + j * tau / 3);
}
void View::shot(const Ammo& a) {
    Vec p = at(a.p);
    if (!inView(p, 65))
        return;
    constexpr Ink col = friendlyBlue;
    float angle = a.v.angle();
    float age = a.age * step;
    Vec dir = a.v.unit();
    switch (a.type) {
        case Shot::Missile:
        case Shot::Wasp: {
            bool wasp = a.type == Shot::Wasp;
            Vec jet = p - dir * (wasp ? 9 : 13);
            d.glow(p, 37, col.fade(.61f));
            d.line(jet - dir * 17, jet, 3.4f, col, .8f);
            d.sprite(weaponSprite(wasp ? Hive : Salvo), p, wasp ? 27 : 37, wasp ? 27 : 37, angle + .67f);
            d.glow(jet, 17, Ink(0xffba33, .8f));
            break;
        }
        case Shot::Disc:
        case Shot::Satellite:
            d.glow(p, 44, col.fade(.61f));
            d.ring(p, 18, 2, col.fade(.62f), .69f, t * 15, 1, .84f);
            d.sprite(weaponSprite(Razor), p, 42, 42, t * 13 + a.phase * 5);
            break;
        case Shot::Fireball:
            d.glow(p, 38, col.fade(.6f));
            d.sprite(weaponSprite(Comet), p, 30, 30, angle + .59f);
            break;
        case Shot::Petal:
            d.line(p - dir * 14, p, 3, col.fade(.76f), .7f);
            d.glow(p, 21, col.fade(.53f));
            d.diamond(p, 5, col, 1, .7f);
            d.diamond(p, 3, white, 1, .6f);
            break;
        default:
            d.glow(p, 17, col.fade(.51f));
            d.line(p - dir * min(15.f, age * 243), p, 5, col.fade(.7f), .7f);
            d.line(p - dir * 8, p, 2.4f, white, .66f);
            break;
    }
}
} // namespace mf

namespace mf {
void View::hazard(const Ground& f) {
    Vec p = at(f.p);
    if (f.type != Hazard::Rift && !inView(p, f.radius * 1.6f))
        return;
    float r = f.radius;
    float age = (f.age - f.delay) * step;
    float left = 1.f - sat(float(f.age - f.delay) / max(1, f.duration));
    float pulse = .7f + .3f * std::sin(age * 19);
    constexpr Ink c = friendlyBlue;
    switch (f.type) {
        case Hazard::Rift: {
            Vec b = at(f.end);
            d.line(p, b, r * 1.7f, Ink(0xfa2450, age < 0 ? .14f : .62f), .44f);
            d.line(p, b, age < 0 ? 2.f : r * .68f, Ink(0xff4870, pulse), .77f);
            for (float k : {-1.f, 1.f}) {
                Vec off = (p - b).unit().perp() * r * k;
                d.line(p + off, b + off, 2, red.fade(.82f), .58f);
            }
            break;
        }
        case Hazard::Aim:
        case Hazard::Acid: {
            constexpr Ink danger = hostileRed;
            d.disk(p, r, danger.fade(age < 0 ? .12f : .27f), 1, 28, .6f);
            d.ring(p, r, 2, danger.fade(.84f), 1, 0, 1, .63f);
            if (age < 0) {
                target(p, r * (1.f - sat(float(f.age) / max(1, f.delay))), danger, -t * 4);
                d.ring(p, r - 7, 3, danger.fade(pulse), .76f, age * 4, 1, .65f);
            } else {
                d.glow(p, r * 1.35f, danger.fade(.47f));
                for (int j = 0; j < 7; ++j) {
                    Vec a = p + polar(2.4f * j + t * .42f, r * noise(j * 737));
                    d.ring(a, 9 * pulse, 1.2f, danger.fade(.78f), 1, 0, .72f, .7f, 13);
                }
            }
            break;
        }
        case Hazard::Bomb: {
            float u = sat(float(f.age) / max(f.delay, 1));
            d.disk(p, r, c.fade(.1f), 1, 28, .5f);
            d.ring(p, r, 2, c.fade(.69f));
            d.ring(p, r, 4, c, u, t * 4);
            d.ring(p, 28 + r * .65f * (1 - u), 1.6f, c.fade(.73f), 1, 0, .8f, .63f);
            target(p, 33, c, t * 1.7f);
            d.glow(p, 79, c.fade(.43f * u));
            if (u > .46f) {
                Vec q = p + Vec{46, -613} * (1 - u) * 1.84f;
                d.line(q, q + Vec{14, -160}, 9, c.fade(.45f), .8f);
                d.glow(q, 87, orange.fade(.8f));
                d.sprite(weaponSprite(Nova), q, 72, 72, 2.37f);
            }
            break;
        }
        case Hazard::Mine:
            d.glow(p, 58, c.fade(pulse * .7f));
            d.ring(p, r, 1.7f, c.fade(.47f), 1, 0, 1, 0, 32);
            d.ring(p, r * .85f, 1.5f, c.fade(.65f * pulse), 1, 0, 1, .55f, 28);
            d.disk(p, 14, ink);
            d.ring(p, 12, 3, age < 0 ? white : c, 1, 0, 1, .35f, 8);
            d.diamond(p, 6, white.fade(pulse));
            for (int j = 0; j < 3; ++j)
                d.ring(p, 19, 3, c, .15f, t * 2 + j * tau / 3, 1, .65f, 12);
            break;
        case Hazard::Well: {
            float sz = r * std::sin(pi * left) * .64f;
            d.glow(p, r * 1.36f, c.fade(.24f));
            d.ring(p, r, 2, c.fade(.66f));
            for (int j = 0; j < 5; ++j) {
                float a = t * 4 + j * tau / 5;
                Vec prev = p;
                for (int k = 1; k <= 18; ++k) {
                    float u = k / 18.f;
                    Vec q = p + polar(a + u * 3.6f, r * u);
                    d.line(prev, q, 4 * (1 - u) + .5f, c.fade(.7f * (1 - u)), .87f);
                    prev = q;
                }
            }
            d.disk(p, 18 + sz * .28f, 0x090625);
            d.ring(p, 17 + sz * .30f, 2, c, 1, t, 1, .89f);
            d.sprite(weaponSprite(Vortex), p, 54, 54, age * 3);
            break;
        }
        case Hazard::Ember: {
            if (f.tier == 5) {
                d.disk(p + Vec{-7, -4}, 9, orange.fade(left));
                d.disk(p + Vec{7, -4}, 9, orange.fade(left));
                d.tri(p + Vec{-16, -2}, p + Vec{16, -2}, p + Vec{0, 16}, orange.fade(left));
            }
            d.glow(p, r * 1.44f, c.fade(.26f * left), .86f);
            if (!d.low || r > 56)
                for (int j = 0; j < 5; ++j) {
                    float u = wrap(age * 1.7f + noise(j + 97), 1);
                    Vec q = p + polar(noise(j) * tau, r * .67f) - Vec{0, u * 18};
                    d.tri(q - Vec{4, 0}, q + Vec{4, 0}, q - Vec{0, 13 + 8 * u}, c.fade(.62f * (1 - u) * left),
                          .83f);
                }
            d.ring(p, r, 1.8f, c.fade(.68f * left), 1, 0, 1, .4f, 24);
            break;
        }
        case Hazard::Flare:
            d.glow(p, r * 1.27f, c.fade(.48f));
            d.ring(p, r, 2.5f, c.fade(.8f));
            d.sprite(weaponSprite(Flare), p, 39, 39, t * 2);
            break;
    }
}
void View::effect(const Fx& f) {
    float u = sat(float(game.tick - f.start) / f.duration);
    float v = 1 - u;
    float ease = 1 - v * v;
    float z = f.size;
    Vec p = at(f.p), b = at(f.b);
    Ink color = f.color;
    if (f.type == Effect::Arc || f.type == Effect::Rocket || f.type == Effect::Streak)
        color = friendlyBlue;
    if (f.type == Effect::Trail)
        return;
    if (f.type != Effect::Beam && f.type != Effect::Arc && f.type != Effect::Rocket && !inView(p, z + 41))
        return;
    auto chips = [&](int count, float radius, bool rectangular) {
        if (d.low)
            count = (count + 1) / 2;
        for (int i = 0; i < count; ++i) {
            u32 seed = f.seed + 277u * i;
            Vec axis = polar(noise(seed) * tau);
            Vec q = p + axis * (radius * ease * (.31f + noise(seed + 1) * .8f)) + Vec{0, 11 * u * u};
            float size = (1.5f + noise(seed + 2) * 4.f) * v;
            Ink col = blend(color, white, noise(seed + 6) * v);
            if (rectangular)
                d.diamond(q, size, col.fade(v), 1.4f, .7f);
            else
                d.line(q - axis * size * 2.31f, q, 1 + size * .38f, col.fade(v), .78f);
        }
    };
    switch (f.type) {
        case Effect::Sparks:
            if (!d.low)
                chips(4, z * 1.7f, false);
            d.glow(p, 31, color.fade(.44f * v));
            break;
        case Effect::Pop:
            chips(z > 70 ? 28 : 8, z * 1.16f, true);
            d.glow(p, z * 1.7f, color.fade(v * .34f));
            if (!d.low)
                d.ring(p, z * ease, .5f + 2 * v, color.fade(v * .55f), 1, 0, 1, .67f, 18);
            if (z > 70)
                sparkle(p, z * v, color.fade(v));
            break;
        case Effect::Blast: {
            d.glow(p, z * 1.46f, color.fade(.32f * v));
            float size = z * (.91f + .77f * ease);
            int sheet = clamp(int(u * 8), 0, 7);
            d.sprite(blastSprite(sheet), p, size, size, noise(f.seed) * tau, Ink(0xffffff, .93f - .32f * u));
            chips(z > 100 ? 24 : 7, z * 1.29f, false);
            break;
        }
        case Effect::Ring:
        case Effect::NovaRing:
        case Effect::Pulse:
            d.ring(p, z * ease, 1 + 5 * v, color.fade(v * .86f), 1, 0, 1, .75f);
            if (f.type == Effect::NovaRing) {
                d.ring(p, z * ease * .83f, 8 * v, color.fade(v * .26f), 1, 0, 1, .84f);
                chips(26, z, false);
            }
            break;
        case Effect::Arc: {
            int steps = clamp(int((b - p).len() * .059f), 4, 24);
            Vec axis = (b - p).perp().unit();
            Vec q = p;
            for (int j = 1; j <= steps; ++j) {
                float offset = j == steps ? 0 : (noise(f.seed + u32(j * 27 + game.tick / 4)) - .5f) * 27;
                Vec end = mix(p, b, j / float(steps)) + axis * offset;
                d.line(q, end, z * 2, color.fade(.22f * v), .8f);
                d.line(q, end, z * .84f, color.fade(.82f * v), .8f);
                d.line(q, end, 1.7f, white.fade(.92f * v), .79f);
                q = end;
            }
            d.glow(b, 58, color.fade(v * .65f));
            break;
        }
        case Effect::Beam:
            d.line(p, b, 2.6f * z * v, color.fade(.17f * v), .76f);
            d.line(p, b, z * v, color.fade(.83f * v), .8f);
            d.line(p, b, max(1.f, z * .35f * v), white.fade(.88f * v), .7f);
            break;
        case Effect::Ping:
            d.diamond(p, z * v, color.fade(v), 1.28f, .74f);
            break;
        case Effect::Streak: {
            auto q = p - f.b * (u * .084f);
            d.glow(q, 2.5f * z, color.fade(.39f * v));
            d.line(p, q, z * v, color.fade(.44f * v), .74f);
            break;
        }
        case Effect::Warp:
            d.glow(p, z * 1.4f, color.fade(.57f * v));
            d.ring(p, z * ease, 5 * v, color.fade(v), 1, 0, .57f, .8f);
            for (int j = 0; j < 12; ++j) {
                Vec q = p + Vec{(noise(f.seed + j) - .5f) * z, -u * 164};
                d.line(q, q - Vec{0, 85}, 2, color.fade(.76f * v), .76f);
            }
            break;
        case Effect::Rocket: {
            Vec q = mix(p, b, u * u);
            d.line(q, p, 6, color.fade(.45f * v), .77f);
            d.glow(q, 67, color.fade(.66f));
            d.sprite(weaponSprite(Nova), q, 43, 43, -.78f);
            break;
        }
        default:
            break;
    }
}
void View::flight(bool shadow) {
    if (game.flight < 0)
        return;
    Vec dir = game.flightDir;
    for (int wing = -1; wing <= 1; ++wing) {
        Vec p = at(game.fighter(wing));
        float size = wing == 0 ? 133 : 105;
        if (!inView(p, 328))
            continue;
        if (shadow) {
            d.sprite({Interceptor}, p + Vec{-25, 71}, size * .84f, size * .84f, dir.angle() + pi / 2,
                     Ink(0x010518, .64f));
            continue;
        }
        for (float side : {-1.f, 1.f}) {
            Vec tip = p + dir.perp() * (size * .462f * side) - dir * (size * .219f);
            d.line(tip, tip - dir * 238, 2, ice.fade(.61f), .84f);
            Vec engine = p + dir.perp() * (size * .096f * side) - dir * (size * .36f);
            float plume = size * (.73f + .22f * std::cos(t * 47 + wing * 3 + side));
            d.glow(engine, 67, orange.fade(.87f));
            Vec w = dir.perp() * (size * .064f);
            d.tri(engine + w, engine - w, engine - dir * plume, orange.fade(.89f), .77f);
            d.tri(engine + w * .6f, engine - w * .6f, engine - dir * (plume * .65f), white, .86f);
        }
        d.sprite({Interceptor}, p, size, size, dir.angle() + pi / 2);
        d.glow(p + dir * (size * .162f), 26, aqua.fade(.41f));
    }
}
void View::collapse(Vec p, int age) {
    // Freeze at impact. An expanding ring of sparks and a last vertical beam
    // mark the lost signal before the pilot portrait comes up on the debrief.
    if (age >= finaleTicks)
        return;
    float u = age / float(finaleTicks);
    float fade = 1 - u;
    float blast = smooth(age / 10.f);
    float spread = 1 - fade * fade;
    Ink c = game.stats.crowned ? gold : Ink(0xff394a);
    if (age < 15) {
        const bool idle = game.pilotFrame() == idleFrame;
        const float w = idle ? game.face * 100.f : (game.pose == 0 ? game.face : 1) * 85.f;
        d.sprite(runner(game.pilotFrame()), p, w, idle ? 91.f : 86.f, 0, white.fade(1 - blast), .93f, .7f);
    }
    d.glow(p, 311, c.fade(.58f * fade));
    d.ring(p, 364 * spread, 1 + 8 * fade, c.fade(.76f * fade), 1, 0, .75f, .66f);
    d.ring(p, 208 * spread, 1 + 5 * fade, gold.fade(.81f * fade), 1, 0, 1, .79f);
    d.line({p.x, 0}, {p.x, 720}, 27 * fade * fade, c.fade(.72f * blast * fade), .83f);
    if (age < 41) {
        float f = age / 41.f;
        float r = 138 + 132 * spread;
        d.sprite(blastSprite(int(8 * f)), p, r, r, 0, Ink(0xffffff, 1 - f * f));
    }
    for (int i = 0; i < (d.low ? 28 : 68); ++i) {
        Vec axis = polar(noise(i + 292) * tau);
        Vec q = p + axis * (spread * (116 + 344 * noise(i * 533))) + Vec{0, u * u * 111};
        Ink chip = blend(c, white, noise(i + 89)).fade(fade);
        d.line(q - axis * (5 + fade * 25), q, 1 + fade * 3, chip, .79f);
        if (i % 5 == 0)
            sparkle(q, 15 * fade, chip);
    }
}
void View::scene() {
    ground();
    if (game.sector() > 0) {
        int arrival = game.tick - game.sector() * 300 * hz;
        if (arrival < 112) {
            float x = arrival / 112.f * 1700 - 203;
            d.glow({x, 312}, 214, accent.fade(.32f), 5);
            for (int i = 0; i < 5; ++i)
                d.line({x + 106 + i * 7, 0}, {x - 153 + i * 7, 720}, 2.4f, accent.fade(.29f), .48f);
        }
        if (game.sector() == 1 || game.sector() == 4) {
            bool snow = game.sector() == 4;
            for (int i = 0; i < (d.low ? 50 : 135); ++i) {
                float speed = 116 + noise(i * 9106) * 127;
                float x = wrap(noise(i + 14) * width + t * (snow ? 36 : 114) - cam.x * 1.2f, width);
                float y =
                    wrap(noise(i * 43) * height + t * speed * (snow ? .39f : 2.27f) - cam.y * 1.28f, height);
                if (snow)
                    d.diamond({x + std::sin(t * 2 + i) * 32, y}, 1.85f, ice.fade(.43f), 1, .5f);
                else
                    d.line({x, y}, {x + 3, y + 13}, 1.35f, ice.fade(.21f), .46f);
            }
        }
    }
    for (auto& f : game.fields)
        hazard(f);
    assistGround();
    for (auto& item : game.loot)
        prize(item);
    flight(true);
    for (auto& m : game.mobs)
        enemy(m, true);
    for (auto& m : game.mobs)
        if (!m.boss())
            enemy(m, false);
    for (auto& f : game.fx)
        if (f.type != Effect::Arc)
            effect(f);
    for (auto& m : game.mobs)
        if (m.boss())
            enemy(m, false);
    for (auto& s : game.shots)
        shot(s);
    for (auto& f : game.fx)
        if (f.type == Effect::Arc)
            effect(f);
    for (int i = 0; i < game.allyCount; ++i) {
        Vec q = at(game.friendPos(i));
        int id = 6 + int(game.stride * .75f) % 6;
        d.sprite({Light}, q + Vec{0, 19}, 48, 16, 0, ink);
        d.glow(q, 42, orange.fade(.37f));
        for (Vec off : array<Vec, 4>{Vec{-1, 0}, {1, 0}, {0, -1}, {0, 1}})
            d.sprite(fanSprite(id), q + off, game.face * 46, 46, 0, Ink(0x5cfcde, .68f), 1);
        d.sprite(fanSprite(id), q, game.face * 46, 46);
        d.glow(q + Vec{5.f * game.face, -12}, 13, red.fade(.75f));
        d.diamond(q + Vec{0, 23}, 3, gold, .62f);
    }
    int r = game.mounts[Beacon].rank;
    for (int j = 0; j < (r >= 5 ? 3 : r >= 2 ? 2 : r); ++j) {
        auto p = at(game.pos + polar(game.tick * .043f + j * 2.7f, 114));
        d.glow(p, 54, gold.fade(.27f));
        d.sprite(weaponSprite(Beacon), p, 46, 46);
    }
    for (auto& a : game.darts) {
        auto p = at(a.p);
        if (a.ttl <= 0 || !inView(p, 26))
            continue;
        Ink c = hostileRed;
        Vec prev = p - a.v.unit() * 16;
        d.glow(p, 27, c.fade(.72f));
        d.line(prev, p, 6, c.fade(.54f), .76f);
        d.disk(p, a.radius + 2.2f, 0x32091d, 1, 11);
        d.disk(p, a.radius + 1.1f, red.lit(1.24f), 1, 11);
        d.disk(p, a.radius * .71f, Ink(0xfff0d5).lit(1.4f), 1, 10);
    }
    flight(false);
    assistSprites();
    if (game.page == Page::Results)
        collapse(at(game.pos), resultsTime - game.timer);
    else
        pilot(at(game.pos));
    if (game.page == Page::Combat && game.focus.sq() > 0) {
        Vec tip = at(game.pos) + game.focus * 87;
        Vec edge = tip - game.focus * 13, wing = game.focus.perp() * 9;
        for (float side : {-1.f, 1.f}) {
            d.line(edge + wing * side, tip, 7, ink);
            d.line(edge + wing * side, tip, 3, aqua);
        }
    }
    int motes = d.low ? 21 : 65;
    for (int i = 0; i < motes; ++i) {
        float factor = noise(i * 71 + 22);
        Vec p = {wrap(noise(i + 43) * width + t * (3 + 26 * factor) - cam.x * 1.16f, width),
                 wrap(noise(i * 119) * height - t * (13 + factor * 45) - cam.y * 1.13f, height)};
        float u = .5f + .5f * std::sin(t * 2 + i * 139);
        d.line(p, p + Vec{-2, 3 + factor * 2}, 1.2f, (i % 3 == 0 ? accent : gold).fade(.42f * u), .68f);
    }
}
} // namespace mf

namespace mf {
void View::moon() {
    // The winged shadow is a projection on the deck. Its torn edge moves
    // more slowly than the foreground so a warning stays near the camera.
    int age = game.moonAge();
    if (age < 0)
        return;
    float a = smooth(age * .026f) * smooth((hz * 10 - age) * .015f);
    Ink scarlet(0xf80d36, a);
    d.gradient(0, 0, width, 260, scarlet.fade(.21f), scarlet.fade(0));
    d.gradient(0, height - 178, width, 178, scarlet.fade(0), scarlet.fade(.16f));
    Vec p = at(mix(game.moonOrigin, game.pos, .77f)) - Vec{0, 72};
    const float squash = .8f;
    light(p, 402, scarlet.fade(.48f));
    d.glow(p, 416, scarlet.fade(.46f), squash);
    d.disk(p, 171, scarlet.fade(.22f), squash, 76, .4f);
    // Broken horizontal bands give the moon a slowly shifting pixel texture.
    for (int i = -32; i <= 32; ++i) {
        float y = i * 5.f;
        float r = std::sqrt(sqr(167) - y * y);
        float n = noise(2288 + i * 33);
        float x = -r + wrap(n + t * .062f, 1.f) * 1.62f * r;
        d.block(p.x + x, p.y + y * squash, min(r - x, 156 * n + 12), 4, Ink(0xff7352, a * (.10f + n * .26f)),
                .62f);
    }
    d.ring(p, 171, 3, Ink(0xff9075, a * .51f), 1, 0, squash, .7f, 94);
    for (int i = 0; i < 3; ++i) {
        float angle = t * .33f + i * tau / 3;
        d.ring(p, 187, 2, scarlet.fade(.56f), .23f, angle, squash, .55f);
        Vec mark = polar(angle, 187);
        d.diamond({p.x + mark.x, p.y + mark.y * squash}, 6, Ink(0xffbf90, a * .68f));
    }
    d.sprite(mothSprite(swarmKinds), p + Vec{0, 28}, 531, 288, 0, Ink(0x040216, .64f * a));
}
} // namespace mf
