// SPDX-License-Identifier: MPL-2.0
#include "sim.hpp"

namespace mf {
namespace {
using Phase = RescuePhase;
constexpr u32 yellow = 0xffdb33, sky = 0x429fff;
void sweep(Game& g, Vec from, Vec to, float radius, float damage, bool slam = false) {
    auto hit = [&](Vec p, float r) { return segdist2(p, from, to) <= sqr(radius + r); };
    for (auto& m : g.mobs) {
        if (!m.live() || m.kind == ender || !hit(m.p, m.rad()))
            continue;
        if (m.boss()) {
            if (damage > 0 || slam)
                g.hurtMob(m, slam ? m.total * .08f : damage);
        } else {
            m.hp = 0;
            m.assisted = true;
        }
    }
    std::erase_if(g.darts, [&](const Dart& d) {
        if (!hit(d.p, d.radius))
            return false;
        g.effect(Effect::Ping, d.p, {}, 12, 11, slam ? sky : yellow);
        return true;
    });
}
void blast(Game& g, Vec p, float radius, float damage, bool slam = false) {
    sweep(g, p, p, radius, damage, slam);
    g.effect(Effect::Blast, p, {}, 23, radius, slam ? sky : yellow);
    g.effect(Effect::Ring, p, {}, 25, radius, slam ? sky : yellow);
}
// Aim near the pilot, even if the closest remaining enemies are off the deck.
Vec target(Game& g, Vec origin, float reach, bool favorBoss) {
    auto& a = g.assist;
    float best = 1e9f;
    Vec goal = g.pos + a.rng.dir() * (reach * .72f);
    for (const auto& m : g.mobs) {
        if (!m.live() || m.kind == ender || !g.inStrike(m.p, 0))
            continue;
        float cost = (m.p - origin).sq() + (m.p - g.pos).sq() * .5f;
        if (favorBoss && m.boss() && (m.p - g.pos).sq() < sqr(reach + slamRadius))
            cost -= 1e6f;
        if (cost < best) {
            best = cost;
            goal = m.p + m.v.limit(155) * .46f;
        }
    }
    return g.pos + (goal - g.pos).limit(reach);
}
void blossom(Game& g) {
    auto& f = g.assist.fruit;
    if (--f.cooldown <= 0) {
        f = {0, 4 * hz, g.pos, target(g, g.pos, 255, false), g.assist.rng.range(0, tau)};
        g.sfx(Sound::Tap);
    } else if (f.age < 0) {
        return;
    } else {
        ++f.age;
    }
    if (f.age == bounceTicks) {
        blast(g, f.end, 105, 220);
        g.sfx(Sound::Burst);
    } else if (f.age == bounceTicks + scatterTicks) {
        for (int i = 0; i < bananaCount; ++i)
            blast(g, f.banana(i), 72, 78);
        g.sfx(Sound::Impact);
        f.age = -1;
    } else if (f.age > 0 && f.age < bounceTicks && f.age % (bounceTicks / 3) == 0) {
        g.effect(Effect::Ring, f.bunch(), {}, 14, 27, yellow);
        g.sfx(Sound::Tap);
    }
}
void duo(Game& g) {
    auto& a = g.assist;
    int j = a.jump(), p = a.punch();
    if (j == 0) {
        a.launch = a.juju;
        a.landing = target(g, g.pos + g.vel * .6f, 275, true);
    }
    if (j <= jumpTicks) {
        a.juju = mix(a.launch, a.landing, smooth(float(j) / jumpTicks));
        if (j == jumpTicks) {
            blast(g, a.landing, slamRadius, 0, true);
            g.shock = max(g.shock, 8);
            g.sfx(Sound::Impact);
        }
    } else if (j > jumpTicks + 10) {
        a.juju += (g.pos + Vec{-86, -42} - a.juju).limit(8);
    }
    if (p == 0) {
        Vec dir = (target(g, a.boxer, 310, false) - a.boxer).unit();
        a.anchor = g.pos;
        a.rear = a.boxer;
        // Keep the windup and its telegraph together. Reserve room above
        // and below for the HUD when the punch points up or down.
        Vec offset = a.rear - g.pos - g.framing;
        float reach = 398;
        if (std::abs(dir.y) > .01f)
            reach = clamp((std::copysign(257.f, dir.y) - offset.y) / dir.y, 215.f, 398.f);
        a.fist = a.rear + dir * reach;
    }
    if (p < chargeTicks) {
        Vec delta = (g.pos - a.anchor) * .85f;
        a.anchor = g.pos;
        a.boxer += delta;
        a.fist += delta;
        a.rear = a.boxer;
    }
    if (p >= chargeTicks && p < chargeTicks + slideTicks) {
        Vec last = a.boxer;
        float u = (p - chargeTicks + 1.f) / slideTicks;
        a.boxer = mix(a.rear, a.fist, 1 - sqr(1 - u));
        if (p == chargeTicks) {
            g.sfx(Sound::Flyby);
            g.effect(Effect::Beam, a.rear, a.fist, 18, 16, yellow);
        }
        sweep(g, last, a.boxer, punchRadius, 0);
        // Resolve a single boss hit per punch, regardless of how many frames overlap.
        for (auto& m : g.mobs) {
            int strike = g.tick - p;
            if (m.live() && m.boss() && m.lastPunch != strike &&
                segdist2(m.p, last, a.boxer) <= sqr(punchRadius + m.rad())) {
                m.lastPunch = strike;
                g.hurtMob(m, 450);
            }
        }
    } else if (p >= chargeTicks + slideTicks) {
        a.boxer += (g.pos + Vec{86, 42} - a.boxer).limit(14);
    }
}
} // namespace

void Game::rehearse(int index) {
    if (page != Page::Assists || index < 0 || index >= assistCount)
        return;
    page = Page::Title;
    begin(Salvo);
    assist.practice = true;
    assist.index = index;
    assist.captive = pos + Vec{194, 0};
    assist.change(Phase::Captive);
    bloodMoon = false;
    bannerTtl = 0;
    nextRescue = limitTick;
}
void Game::assistBannerTick() {
    if (++assist.age < cutInTicks)
        return;
    assist.change(Phase::Active);
    assist.juju = assist.captive + Vec{-34, 0};
    assist.boxer = assist.captive + Vec{34, 0};
    assist.remaining = assist.spec().duration;
    effect(Effect::Warp, assist.captive, {}, 26, 100, yellow);
    sfx(Sound::Launch);
}
void Game::assistCombat() {
    auto& a = assist;
    if (a.gifts & assistRoster[0].bit)
        blossom(*this);
    if (a.phase == Phase::Active) {
        if (a.practice && a.age % 96 == 0)
            for (int i = 0; i < 13; ++i)
                spawn(i % 5, pos + polar(tau * i / 13 + a.age, 325));
        switch (a.spec().id) {
            case Partner::BananaJuju:
                duo(*this);
                break;
        }
        ++a.age;
        if (--a.remaining == 0) {
            a.change(Phase::Extract);
            sfx(Sound::Flyby);
        }
    } else if (a.phase == Phase::Extract && ++a.age >= vineTicks) {
        a.change(Phase::Idle);
        bool first = !(a.gifts & a.spec().bit);
        a.gifts |= a.spec().bit;
        toast(string(a.spec().gift) + (first ? "  /  Acquired" : "  /  Already equipped"), yellow);
        sfx(Sound::Reward);
    }
}
void Game::assistEncounter() {
    auto& a = assist;
    if (a.practice && ((a.phase == Phase::Idle && ++a.age >= 10 * hz) || tick >= 105 * hz)) {
        enterTitle();
        page = Page::Assists;
        return;
    }
    if (a.phase == Phase::Captive) {
        if ((a.captive - pos).sq() <= sqr(53)) {
            a.change(Phase::Banner);
            if (!a.practice && !(profile.assists & a.spec().bit)) {
                profile.assists |= a.spec().bit;
                if (onSave)
                    onSave(profile);
            }
            sfx(Sound::Rescue);
        } else if (++a.age >= 50 * hz) {
            if (a.practice) {
                enterTitle();
                page = Page::Assists;
            } else {
                a.change(Phase::Idle);
                toast("Rescue signal lost", yellow);
            }
        }
        return;
    }
    // Sample a separate random wave in each part of the run. The trigger is
    // a kill, never the clock crossing a particular second. Leave gaps for combat.
    if (a.practice || a.phase != Phase::Idle || a.offered >= a.budget || tick >= sunTick ||
        stats.kills == a.lastKills)
        return;
    a.lastKills = stats.kills;
    int first = 3 + 48 * a.offered / a.budget;
    int last = 48 * (a.offered + 1) / a.budget - 2;
    int w = waveNo();
    if (w < first)
        return;
    if (!a.signalAt && a.rollWave != w) {
        a.rollWave = w;
        if (a.rng.n(max(1, last - w + 1)) == 0)
            a.signalAt = stats.kills + a.rng.n(36);
    }
    if (!a.signalAt || stats.kills < a.signalAt)
        return;
    a.signalAt = 0;
    ++a.offered;
    a.index = a.rng.n(assistCount);
    for (int i = 0; i < assistCount && (a.seen & a.spec().bit); ++i)
        a.index = (a.index + 1) % assistCount;
    a.seen |= a.spec().bit;
    Vec dir = a.rng.dir();
    a.captive = pos + Vec{dir.x * 330, dir.y * 192};
    a.change(Phase::Captive);
    toast(string("Rescue  /  ") + a.spec().name, yellow);
    sfx(Sound::Lock);
}
} // namespace mf
