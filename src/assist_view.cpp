// SPDX-License-Identifier: MPL-2.0
#include "view.hpp"

namespace mf {
namespace {
using Phase = RescuePhase;
constexpr Ink sun = 0xffdc36, sea = friendlyBlue;
constexpr Sprite team(float x, float y, float w, float h) {
    return {JujuTeam, {x / 720, y / 480, w / 720, h / 480}};
}
constexpr Sprite loot(float x, float y, float w, float h) {
    return {JujuLoot, {x / 720, y / 360, w / 720, h / 360}};
}
constexpr Sprite ready = team(28, 10, 170, 230), jump = team(242, 1, 186, 205), land = team(493, 9, 184, 234);
constexpr Sprite guard = team(18, 244, 175, 231), wind = team(221, 269, 215, 207),
                 punch = team(448, 269, 270, 206);
constexpr Sprite bound = loot(2, 3, 432, 353), flower = loot(436, 3, 220, 175);
constexpr Sprite bunch = loot(424, 180, 172, 166), banana = loot(598, 194, 122, 150);

constexpr Sprite powdurFrame(int i) {
    return {PowdurTeam, {(i % 3) / 3.f, (i / 3) / 2.f, 1.f / 3, .5f}};
}
constexpr Sprite emberFrame(int i) {
    return {EmberTeam, {(i % 3) / 3.f, (i / 3) / 2.f, 1.f / 3, .5f}};
}
constexpr Sprite kitten(int i) {
    return {EmberStrays, {(i % 2) * .5f, (i / 2) * .5f, .5f, .5f}};
}
constexpr Sprite rexFrame(int i) {
    return {RexworthTeam, {(i % 3) / 3.f, (i / 3) / 2.f, 1.f / 3, .5f}};
}
constexpr Sprite rexAim(int i) {
    return {RexworthAim, {(i % 3) / 3.f, (i / 3) / 2.f, 1.f / 3, .5f}};
}
// In the last atlas cell the shoulder is at (128,244), elbow at (230,244)
// and muzzle at (422,201). Only the sleeve flexes during draw and recoil.
void drawPistol(Draw& d, Vec shoulder, Vec tip, Vec axis, float side) {
    constexpr float scale = 54.f / 512;
    Vec down = axis.perp() * side;
    Vec elbow = tip - axis * (192 * scale) + down * (43 * scale);
    auto part = [&](int x0, int x1, Vec left, Vec right) {
        Vec top = down * (-84 * scale), bottom = down * (68 * scale);
        Sprite uv{RexworthAim, {(1024.f + x0) / 1536, 672.f / 1024, (x1 - x0) / 1536.f, 152.f / 1024}};
        d.quad(left + top, right + top, right + bottom, left + bottom, white, uv);
    };
    part(80, 230, shoulder - (elbow - shoulder) * (48.f / 102), elbow);
    part(230, 440, elbow, elbow + axis * (210 * scale));
}
constexpr Sprite signet = rexFrame(5);
constexpr Ink champagne = 0xffdc88;
constexpr Sprite rose = emberFrame(5);
constexpr Sprite trophy = powdurFrame(5);
constexpr Ink lilac = 0xe1c8ff;
Sprite portrait(const AssistSpec& spec) {
    if (spec.id == Partner::Rexworth)
        return {RexworthBanner};
    if (spec.id == Partner::Ember)
        return {EmberBanner};
    return {spec.id == Partner::Powdur ? PowdurBanner : JujuBanner};
}
void banner(Draw& d, const AssistSpec& spec, float x, float y, float slide) {
    Ink c(spec.color);
    d.block(x - 24, y - 10, 1330, 320, ink);
    d.block(x - 24, y - 5, 1330, 310, c);
    bool rex = spec.id == Partner::Rexworth;
    Ink tip = rex ? white : spec.id == Partner::Ember ? Ink(0xffe4b6) : spec.id == Partner::Powdur ? white : Ink(0xffab16);
    d.gradient(x + 600, y, 700, 300, c, tip, true);
    d.sprite(portrait(spec), {x + 360, y + 150}, 720, 300);
    d.quad({x + 719, y}, {x + 793, y}, {x + 726, y + 300}, {x + 637, y + 300}, c);
    for (int i = 0; i < 4; ++i) {
        float xx = x + 654 + i * 12;
        d.line({xx + 82, y}, {xx, y + 300}, i == 0 ? 10 : 4, rex && i == 1 ? champagne : ink);
    }
    for (int i = 0; i < 12; ++i) {
        float xx = x + 1192 + i * 28;
        d.line({xx + 82, y}, {xx, y + 300}, 13, ink.fade(.12f));
    }
    d.cut(x + 789, y + 43, 326, 44, 3, ink, 13);
    d.text("ASSIST ACTIVATED", x + 814, y + 65, 23, rex ? champagne : c, Heavy, Left, 3, 284);
    d.text(spec.name, x + 765, y + 143, 77, ink, Heavy, Left, -1, 471);
    d.line({x + 751, y + 189}, {x + 1227, y + 189}, 3, ink);
    if (rex) {
        d.text("Gentlemen don't fight.", x + 748, y + 213, 27, ink, Bold);
        d.text("But when they do...", x + 748, y + 245, 27, ink, Bold);
    } else
        d.text(spec.subtitle, x + 748, y + 226, 30, ink, Bold, Left, 0, 480);
    for (int i = 0; i < 7; ++i) {
        float xx = x + 756 + i * 26 + slide * 26;
        d.line({xx, y + 264}, {xx - 8, y + 282}, 12, ink.fade(.68f - i * .09f));
    }
}
void vine(Draw& d, Vec grip, float bend) {
    Vec p = grip;
    for (int i = 1; i <= 27; ++i) {
        Vec q = grip + Vec{float(i) * bend + 9 * std::sin(i * .45f), -30.f * i};
        d.line(p, q, 9, 0x10301c);
        d.line(p, q, 5, 0x6dcd36);
        if (i % 2) {
            Vec side = {i % 4 == 1 ? 22.f : -22.f, -17};
            d.quad(q, q + Vec{0, -15}, q + side, q + Vec{side.x * .6f, 0}, 0x9beb3d);
        }
        p = q;
    }
}
} // namespace

void View::assistMenu() {
    auto& spec = assistRoster[ui.partner];
    bool rex = spec.id == Partner::Rexworth;
    bool ember = spec.id == Partner::Ember;
    bool solo = spec.id != Partner::BananaJuju;
    Ink theme(spec.color);
    bool unlocked = (game.profile.assists & spec.bit) != 0;
    d.block(0, 0, width, height, Ink(0x04091c, .88f));
    d.text("ASSISTS", 66, 98, 55, white, Heavy, Left, 2);
    d.cut(340, 77, 305, 39, 6, unlocked ? aqua : theme, 8);
    d.text(unlocked ? "RESCUED" : "AWAITING RESCUE", 491, 96, 19, ink, Mono, Center, 2);
    d.text(fmt("%02d  /  %02d", ui.partner + 1, assistCount), 1035, 101, 23, white, Mono, Center, 2);
    if (assistCount > 1) {
        d.text("<", assistPrev.mid().x, 103, 42, theme, Heavy, Center);
        d.text(">", assistNext.mid().x, 103, 42, theme, Heavy, Center);
    }
    d.block(67, 168, 1146, 392, Ink(0x101d34, .93f));
    d.block(67, 168, 1146, 4, theme);
    d.sprite(portrait(spec), {379, 302}, 624, 260);
    d.text(spec.name, 91, 476, 49, white, Heavy);
    d.text(spec.subtitle, 92, 525, 25, theme, Bold, Left, 0, 578);
    const char* move = rex ? "DUELLIST" : ember ? "THE STRAYS" : solo ? "SHATTER AURA" : "TEAM ATTACK";
    d.text(fmt("%s   /   %ds", move, spec.duration / hz), 727, 198, 20, theme, Mono, Left, 2);
    d.wrapped(spec.moves, 727, 231, 19, 24, 457, white);
    d.ring({738, 338}, 9, 3, sea);
    d.text("Blue marks friendly attacks", 760, 338, 17, sea);
    d.block(727, 361, 450, 2, muted.fade(.4f));
    d.sprite(rex ? signet : ember ? rose : solo ? trophy : flower, {759, 401}, solo ? 73 : 62, solo ? 73 : 49);
    d.text(spec.gift, 810, 400, 30, white, Heavy, Left, 0, 374);
    d.wrapped(spec.perk, 727, 444, 18.5f, 23, 457, white);
    d.text("RUN ITEM   /   NO BAY REQUIRED", 727, 540, 15, aqua, Mono, Left, 1.35f);
    auto button = [&](Box b, const char* label, Ink bg, Ink fg) {
        d.cut(b.x, b.y, b.w, b.h, 10, bg, 8);
        d.text(label, b.mid().x, b.mid().y, 22, fg, Heavy, Center, 1.5f);
    };
    if (ui.pad.active) {
        button(assistBack, ui.pad.cancel, 0x213353, white);
        button(assistTry, ui.pad.accept, theme, ink);
        d.text("Back", assistBack.mid().x, 592, 16, white, Bold, Center);
        d.text("Try assist", assistTry.mid().x, 592, 16, white, Bold, Center);
    } else {
        button(assistBack, "BACK", 0x213353, white);
        button(assistTry, "TRY ASSIST", theme, ink);
    }
    d.text(unlocked ? "Rescued. Watch for their next signal."
                    : "Rescue this assist during a run to unlock the entry.",
           300, 630, 19, white);
    d.text("Practice leaves your save untouched.", 300, 660, 18, aqua);
}
void View::assistGround() {
    const Assist& a = game.assist;
    if (a.phase == Phase::Captive) {
        Vec q = at(a.captive);
        d.glow(q, 100, sun.fade(.66f));
        d.ring(q, 53, 3, sun, 1, 0, .6f);
    }
    // Use the same landing points and radii as the damage checks.
    const auto& fruit = a.fruit;
    if (fruit.age >= 0 && fruit.age < bounceTicks) {
        float u = float(fruit.age) / bounceTicks;
        d.ring(at(fruit.end), bunchRadius, 2, sea.fade(.55f));
        d.ring(at(fruit.end), bunchRadius, 4, sea, u);
    }
    for (const auto* burst : {&a.fruit, &a.slamFruit}) {
        if (burst->age < bounceTicks)
            continue;
        float u = float(burst->age - bounceTicks) / scatterTicks;
        for (int i = 0; i < bananaCount; ++i)
            d.ring(at(burst->banana(i, 1)), bananaRadius, 2, sea.fade(.36f + .52f * u));
    }
    if (a.phase != Phase::Active || !a.age || a.spec().id == Partner::Ember)
        return;
    if (a.spec().id == Partner::Rexworth) {
        if ((a.age - 1) % rexCycle >= rexDashStart) {
            Vec start = at(a.rex.start), end = at(a.rex.end);
            Vec dir = (end - start).unit(), side = dir.perp() * rexLane;
            d.line(start, end, 2 * rexLane, sea.fade(.33f));
            for (float s : {-1.f, 1.f}) {
                d.line(start + side * s, end + side * s, 2.5f, sea);
                d.ring(s > 0 ? end : start, rexLane, 2.5f, sea, .5f, dir.angle() - s * pi / 2);
                for (int i = 1; i <= 5; ++i) {
                    Vec point = mix(start, end, i / 6.f);
                    d.line(point - dir * 11 + side * (.5f * s), point, 3, ice);
                }
            }
        }
        return;
    }
    if (a.spec().id == Partner::Powdur) {
        Vec q = at(a.powdur.feet);
        d.disk(q, auraRadius, Ink(0x8060fc, .16f));
        d.ring(q, auraRadius, 4, sea);
        d.ring(q, auraRadius - 5, 1.5f, white.fade(.86f));
        float pulse = float((a.age - 1) % auraInterval) / auraInterval;
        d.ring(q, auraRadius - 18 + 14 * pulse, 2, lilac.fade(.65f * (1 - pulse)));
        for (int k = 0; k < 8; ++k) {
            Vec point = q + polar(t * .82f + k * tau / 8, auraRadius - 5);
            d.glow(point, 24, lilac.fade(.64f));
            d.diamond(point, k % 2 ? 5 : 8, white, 1.42f);
        }
        return;
    }
    int j = (a.age - 1) % leapPeriod, p = (a.age - 1) % punchPeriod;
    if (j <= jumpTicks) {
        Vec q = at(a.landing);
        d.disk(q, slamRadius, Ink(0x116dfb, .27f));
        d.ring(q, slamRadius, 5, sea);
        d.ring(q, slamRadius - 6, 2, ice);
        d.ring(q, slamRadius, 6, white, float(j) / jumpTicks);
        target(q, 30, sea, t * 2);
    }
    if (p < chargeTicks + slideTicks) {
        Vec u = (a.fist - a.rear).unit(), v = u.perp() * punchRadius;
        Vec start = at(a.rear), end = at(a.fist);
        d.line(start, end, punchRadius * 2, sea.fade(p < chargeTicks ? .22f : .38f));
        // The swept hitbox includes a half-circle at either end.
        for (float side : {-1.f, 1.f}) {
            Vec cap = side > 0 ? end : start;
            d.ring(cap, punchRadius, 3, sea, .5f, u.angle() - side * pi / 2);
            d.line(start + v * side, end + v * side, 3, sea);
        }
        for (int i = 1; i <= 4; ++i) {
            Vec q = mix(start, end, i * .21f);
            Ink col = sea.fade(p > i * 11 ? 1.f : .46f);
            d.line(q - u * 17 + v * .34f, q, 5, col);
            d.line(q - u * 17 - v * .34f, q, 5, col);
        }
    }
}
void View::assistSprites() {
    const Assist& a = game.assist;
    auto strays = [&](const auto& cats, bool guards, float gather) {
        // Batch the blue ground marks and then the sprites for the whole pack.
        float size = (guards ? 46.f : 42.f) * (1 - gather);
        for (const auto& cat : cats) {
            Vec q = at(mix(cat.feet, a.ember.feet, gather));
            if (!inView(q, 48))
                continue;
            float r = strayRadius * (1 - gather);
            d.disk(q, r, ink.fade(.58f), .38f);
            d.ring(q, r, 2, sea.fade(.88f), 1, 0, .4f);
            d.line(q, q - cat.velocity * (.055f * (1 - gather)), 3, sea.fade(.48f));
        }
        for (const auto& cat : cats) {
            Vec q = at(mix(cat.feet, a.ember.feet, gather));
            if (inView(q, 48))
                d.sprite(kitten(int(cat.stride)), q - Vec{0, size * .26f}, cat.face * size, size);
        }
    };
    if (a.gifts & assistRoster[3].bit)
        strays(a.ember.guards, true, 0);
    if (a.phase == Phase::Captive || a.phase == Phase::Banner) {
        if (a.spec().id == Partner::Rexworth)
            d.sprite(rexFrame(4), at(a.captive) - Vec{0, 24}, 63, 63);
        else if (a.spec().id == Partner::Ember)
            d.sprite(emberFrame(4), at(a.captive) - Vec{0, 22}, 72, 72);
        else if (a.spec().id == Partner::Powdur)
            d.sprite(powdurFrame(4), at(a.captive) - Vec{0, 21}, 66, 66);
        else
            d.sprite(bound, at(a.captive) - Vec{0, 27}, 106, 87);
    } else if ((a.phase == Phase::Active || a.phase == Phase::Extract) && a.spec().id == Partner::Rexworth) {
        const auto& r = a.rex;
        Vec feet = at(r.feet);
        int beat = max(0, a.age - 1) % rexCycle;
        float side = float(r.face);
        d.disk(feet, 22, ink.fade(.62f), .33f);
        if (a.phase == Phase::Extract) {
            float u = float(a.age) / vineTicks, bloom = std::sin(u * pi);
            Vec pivot = feet - Vec{0, 38 + 156 * u * u};
            float size = 81 * (1 - smooth(u * 1.7f));
            d.ring(feet, 52 * bloom, 3, champagne, 1, 0, .37f);
            d.glow(pivot, 116 * bloom, sea);
            d.sprite(rexFrame(0), pivot, side * size, size, 0, {}, smooth(u * 1.7f));
            for (int i = 0; i < 12; ++i) {
                Vec q = pivot + polar(i * tau / 12 + 4 * u, (51 + 19 * (i % 2)) * bloom);
                d.diamond(q, 6 * bloom, i % 2 ? white : champagne, 1.8f);
            }
            d.sprite(signet, pivot, 91 * bloom, 91 * bloom);
        } else if (beat >= rexDashStart) {
            Vec behind = (r.start - r.end).unit();
            for (int i = 0; i < 3; ++i) {
                Vec tail = feet - Vec{0, 16.f + 12 * i};
                d.line(tail, tail + behind * (52.f + i * 14), 4, sea.fade(.75f));
            }
            d.sprite(rexFrame(3), feet - Vec{0, 36}, side * 84, 84);
        } else if (beat < 4) {
            d.sprite(rexFrame(0), feet - Vec{0, 38}, side * 81, 81);
        } else {
            // Eight facing directions for the body, continuous rotation for the arm.
            Vec forward = polar(r.aim);
            float y = forward.y;
            int pose = y < -.924f ? 0 : y < -.383f ? 1 : y > .924f ? 3 : y > .383f ? 4 : 2;
            d.sprite(rexAim(pose), feet - Vec{0, 38}, side * 81, 81);
            int kick = beat < rexDraw ? -1 : (beat - rexDraw) % rexInterval;
            float recoil = kick == 1 ? 3.f : kick == 2 ? 1.5f : kick == 3 ? .5f : 0;
            float angle = (forward * side).angle();
            if (beat < rexDraw)
                angle = mix(side * 1.2f, angle, smooth(float(beat - 4) / (rexDraw - 4)));
            Vec axis = kick < 0 ? polar(angle) * side : forward;
            Vec flash = at(r.barrel(axis, recoil));
            drawPistol(d, at(r.shoulder()), flash, axis, side);
            if (kick >= 0 && kick <= 2) {
                d.glow(flash, 39, sea);
                sparkle(flash, 14 - 3 * kick, white);
            }
        }
    } else if ((a.phase == Phase::Active || a.phase == Phase::Extract) && a.spec().id == Partner::Ember) {
        const auto& e = a.ember;
        Vec feet = at(e.feet);
        float u = a.phase == Phase::Extract ? float(a.age) / vineTicks : 0;
        float scale = 1 - smooth(u);
        strays(e.pack, false, smooth(u * 1.4f));
        Vec pivot = feet - Vec{0, 37 + 140 * u * u};
        d.disk(feet, 24 * scale, ink.fade(.64f), .36f);
        d.sprite(emberFrame(int(e.stride)), pivot, e.face * 86 * scale, 86 * scale, 0, {}, smooth(u));
        if (u > 0) {
            float bloom = std::sin(u * pi);
            d.glow(pivot, 114 * bloom, Ink(a.spec().color));
            for (int k = 0; k < 18; ++k) {
                Vec petal = pivot + polar(k * tau / 18 + u * 6, (65 + k % 3 * 24) * bloom);
                d.diamond(petal, (5 + k % 3) * bloom, k % 3 ? Ink(0xff5671) : white, 1.6f);
            }
            d.sprite(rose, pivot, 84 * bloom, 84 * bloom, -.55f + u);
        }
    } else if ((a.phase == Phase::Active || a.phase == Phase::Extract) && a.spec().id == Partner::Powdur) {
        const auto& p = a.powdur;
        Vec feet = at(p.feet);
        bool departing = a.phase == Phase::Extract;
        float u = departing ? float(a.age) / vineTicks : 0;
        float stride = float(a.age % skipTicks) / skipTicks;
        float hop = departing ? 0 : sqr(std::sin(stride * tau)) * 12;
        float scale = 1 - smooth(u);
        d.disk(feet, 23 * scale, ink.fade(.64f), .34f);
        if (departing) {
            d.glow(feet - Vec{0, 48}, 126 * scale, lilac);
            for (int k = 0; k < 12; ++k) {
                Vec point = feet + polar(k * tau / 12 + 5 * u, 70 * scale) - Vec{0, 210 * u};
                d.diamond(point, 9 * scale, k % 2 ? white : lilac, 2);
            }
        }
        Vec pivot = feet - Vec{0, 40 + hop + 250 * u * u};
        d.sprite(powdurFrame(departing ? 1 : int(4 * stride)), pivot, 86 * scale * p.face, 86 * scale,
                 .045f * std::sin(stride * tau), {}, smooth(u));
    } else if (a.phase == Phase::Active || a.phase == Phase::Extract) {
        int j = max(0, a.age - 1) % leapPeriod, p = max(0, a.age - 1) % punchPeriod;
        Vec q = at(a.juju), b = at(a.boxer);
        float f = a.fist.x < a.rear.x ? -1 : 1, side = a.landing.x < a.launch.x ? -1 : 1;
        if (a.phase == Phase::Extract) {
            float u = float(a.age) / vineTicks;
            Vec sweep = {std::sin(u * pi) * -96 + 670 * u * u, -850 * u * u};
            q += sweep;
            b += sweep;
            vine(d, q + Vec{25, -61}, 9 - 22 * u);
            vine(d, b + Vec{23, -47}, 9 - 22 * u);
            d.sprite(jump, q - Vec{0, 35}, 63, 70, .15f - u * .5f);
            d.sprite(guard, b - Vec{0, 39}, 68, 89, .15f - u * .5f);
        } else {
            float tilt = clamp((a.fist - a.rear).unit().y, -.92f, .92f) * f;
            float h = j < jumpTicks ? 4 * (float(j) / jumpTicks) * (1 - float(j) / jumpTicks) : 0;
            d.disk(q, 27 - 10 * h, ink.fade(.65f), .36f);
            d.disk(b, 34, ink.fade(.65f), .36f);
            if (j < jumpTicks)
                d.sprite(jump, q - Vec{0, 34 + 132 * h}, 64 * side, 71,
                         side * (j / float(jumpTicks) - .5f) * .42f);
            else if (j < jumpTicks + 17)
                d.sprite(land, q - Vec{0, 29}, 51 * side, 64, 0, {}, .45f * sat(1 - (j - jumpTicks) * .13f));
            else
                d.sprite(ready, q - Vec{0, 34}, 54 * side, 73);
            if (p < chargeTicks) {
                float charge = float(p) / chargeTicks;
                Vec fist = b + Vec{-f * (19 + 18 * charge), -55};
                d.glow(fist, 25 + 35 * charge, sea.fade(.7f));
                d.sprite(p < 9 ? guard : wind, b - Vec{f * 8 * charge, 39}, f * (p < 9 ? 64 : 86),
                         85 - float(p) * .1f, -f * charge * .19f, {}, charge * .19f);
                d.ring(fist, 25 - 10 * charge, 3, sea, charge);
                sparkle(fist, 6 + 9 * charge, white);
            } else if (p < chargeTicks + slideTicks + 5)
                d.sprite(punch, b + Vec{10 * f, -35}, 111 * f, 85, tilt);
            else
                d.sprite(guard, b - Vec{0, 39}, 65 * f, 86);
        }
    }
    for (const auto& b : a.rex.rounds) {
        Vec tip = at(b.p);
        if (!inView(tip, 36))
            continue;
        Vec dir = b.velocity / roundSpeed;
        d.line(tip - dir * 27, tip, 5, sea.fade(.36f));
        d.line(tip - dir * 15, tip, 7, sea);
        d.line(tip - dir * 11, tip, 2.5f, ice);
        d.disk(tip, 3, white);
    }
    for (const auto& shard : a.powdur.shards) {
        Vec q = at(shard.p);
        if (!inView(q, 32))
            continue;
        Vec dir = shard.velocity / 520.f;
        Vec tip = q + dir * 11, tail = q - dir * 14, edge = dir.perp() * 5;
        Ink core = shard.origin == ShardOrigin::Award ? Ink(0xad55ff) : Ink(0xedbcff);
        d.line(tail - dir * 15, tip, 3, sea.fade(.5f));
        d.quad(q + dir * 14, q + edge * 1.27f, tail - dir * 3, q - edge * 1.27f, sea);
        d.tri(tip, q + edge, tail, core);
        d.tri(tip, tail, q - edge, 0x7632ed);
        d.line(q - dir * 5, tip, 1.6f, white);
    }
    const auto& fruit = a.fruit;
    if (fruit.age >= 0 && fruit.age < bounceTicks) {
        float u = fruit.age * 3.f / bounceTicks;
        Vec q = at(fruit.bunch());
        d.disk(q, 17, ink.fade(.67f), .41f);
        q.y -= 12 + std::abs(std::sin(pi * u)) * (82 - 18 * u);
        d.glow(q, 46, sea.fade(.55f));
        d.sprite(bunch, q, 44, 42, u * 2.4f);
    }
    for (const auto* burst : {&a.fruit, &a.slamFruit}) {
        if (burst->age < bounceTicks)
            continue;
        for (int i = 0; i < bananaCount; ++i) {
            Vec q = at(burst->banana(i));
            d.glow(q, 27, sea.fade(.58f));
            d.sprite(banana, q, 25, 31, i + burst->age * .17f);
        }
    }
}
void View::assistOverlay() {
    const auto& a = game.assist;
    if (a.gifts & assistRoster[0].bit) {
        d.disk({354, 673}, 22, ink);
        d.ring({354, 673}, 22, 2, sun, 1 - a.fruit.cooldown / (4.f * hz));
        d.sprite(flower, {354, 673}, 37, 30);
    }
    if (a.gifts & assistRoster[1].bit) {
        Vec hub = {a.gifts & assistRoster[0].bit ? 403.f : 354.f, 673};
        d.disk(hub, 22, ink);
        d.ring(hub, 22, 2, lilac, 1 - float(a.powdur.cooldown) / awardInterval);
        d.sprite(trophy, hub, 43, 43);
    }
    if (a.gifts & assistRoster[2].bit) {
        int slot = 0;
        for (int i = 0; i < 2; ++i)
            slot += (a.gifts & assistRoster[i].bit) != 0;
        Vec hub = {354 + slot * 49.f, 673};
        d.disk(hub, 22, ink);
        d.ring(hub, 22, 2, champagne, 1 - float(a.rex.cooldown) / signetInterval);
        d.sprite(signet, hub, 46, 46);
    }
    if (a.gifts & assistRoster[3].bit) {
        int slot = 0;
        for (int i = 0; i < 3; ++i)
            slot += (a.gifts & assistRoster[i].bit) != 0;
        Vec hub = {354 + slot * 49.f, 673};
        d.disk(hub, 22, ink);
        d.ring(hub, 22, 2, assistRoster[3].color);
        d.sprite(rose, hub, 46, 46);
    }
    if (a.practice) {
        d.cut(425, 632, 430, 48, 8, ink.fade(.9f));
        const char* instruction = a.spec().id == Partner::Rexworth ? "Touch Lord Rexworth"
                                  : a.spec().id == Partner::Ember ? "Touch Ember"
                                  : a.spec().id == Partner::Powdur ? "Touch Powdur" : "Touch the pair";
        const char* status = a.phase == Phase::Captive ? instruction : a.gifts ? a.spec().gift : "No damage";
        d.text(fmt("PRACTICE    /    %s", status), 640, 656, 18, white, Bold, Center, 1, 405);
    }
    if (a.phase == Phase::Active) {
        d.cut(768, 23, 161, 47, 6, ink.fade(.88f));
        d.text(a.spec().name, 778, 42, 17, a.spec().color, Heavy, Left, 0, 100);
        d.text(fmt("%02d", (a.remaining + hz - 1) / hz), 916, 42, 20, white, Mono, Right);
        d.block(778, 57, 139.f * a.remaining / a.spec().duration, 4, a.spec().color);
    }
    if (a.phase == Phase::Captive) {
        Vec target = at(a.captive), q = target - Vec{0, a.spec().id == Partner::BananaJuju ? 112.f : 86.f};
        q.x = clamp(q.x, 68.f, 1212.f);
        q.y = clamp(q.y, 138.f, 584.f);
        Vec u = (target - q).unit(), v = u.perp();
        float pulse = (1 + std::sin(t * 6)) * .5f;
        q -= u * (pulse * 13);
        d.glow(q, 98 + 27 * pulse, sun.fade(.55f + .4f * pulse));
        for (float size : {32.f, 25.f}) {
            Ink col = size > 30 ? ink : sun;
            d.tri(q + u * size, q + v * size - u * size * .34f, q - v * size - u * size * .34f, col);
            d.line(q - u * (size * 1.17f), q, size * .81f, col);
        }
        d.line(q - u * 24, q, 5, white);
        d.cut(q.x - 56, q.y - 69, 112, 26, 6, ink);
        d.text(fmt("SAVE  %02d", 50 - a.age / hz), q.x, q.y - 56, 16, sun, Mono, Center, 1);
    }
    if (a.phase == Phase::Banner) {
        float in = smooth(a.age / 22.f), out = smooth((cutInTicks - a.age) / 22.f);
        d.block(0, 0, width, height, ink.fade(.81f * in * out));
        banner(d, a.spec(), (in - out) * 1380, 210, float(a.age) / cutInTicks);
    }
}
} // namespace mf
