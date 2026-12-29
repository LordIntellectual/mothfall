// SPDX-License-Identifier: MPL-2.0
#include "sim.hpp"

namespace mf {
const array<EnemySpec, enemyKinds> species = {{
    {"Silk Scout", 0xffce90, 102, 12, 12, 6, "Follows the light in tight flocks."},
    {"Rosy Maple", 0xff639e, 129, 10, 11, 6, "Weaves across the approach."},
    {"Luna Kite", 0x64ffbe, 142, 15, 14, 7, "Spirals inward on a crescent arc."},
    {"Death's Head", 0xffa640, 79, 41, 19, 11, "Armored ram. Slow until it closes."},
    {"Frost Glass", 0x68d5ff, 122, 18, 14, 7, "Fires a three-way spread at range."},
    {"Redline", 0xff3d44, 137, 21, 15, 10, "Marks a lane before diving through."},
    {"False Eyes", 0xc182ff, 127, 27, 16, 7, "Circles, then casts curving shots."},
    {"Atlas Burner", 0xff8348, 85, 51, 20, 10, "A heavy with a radial death burst."},
    {"Sporelight", 0xc1fe3c, 117, 23, 15, 8, "Leaves pools of corrosive pollen."},
    {"Black Current", 0x4f89ff, 162, 22, 14, 8, "Blinking slalom on a crooked path."},
    {"Candy Floss", 0xff92d8, 184, 16, 12, 7, "Rushes by in rapid pulses."},
    {"Brass Regent", 0xffb72f, 106, 78, 21, 13, "Launches paired tracer volleys."},
    {"Mothman", 0xff3858, 161, 4350, 45, 15, "The original. Casts rings and dives."},
    {"Mantis Mothman", 0xa5ff25, 185, 4700, 45, 16, "Poisons the deck with twin blades."},
    {"Storm Mothman", 0x39cfff, 198, 4900, 46, 16, "Splits the sky with crossfire."},
    {"Oracle Mothman", 0xc05aff, 173, 5250, 46, 17, "Draws spirals and traps the unwary."},
    {"Mothman Aurelius", 0xffb436, 192, 188000, 62, 20, "Crowned ruler of the midnight brood."},
    {"The Last Light", 0xff559f, 205, 1, 70, 25, "Immortal. Everything ends at dawn."},
}};

Vec Game::offscreen(float angle, float extra) const {
    auto v = polar(angle);
    float edge = min((width * .5f + 70) / max(.0001f, std::abs(v.x)),
                     (height * .5f + 70) / max(.0001f, std::abs(v.y)));
    return pos + framing + v * (edge + extra);
}
void Game::spawn(int k, Vec p) {
    if (mobs.size() >= maxMobs) {
        if (k < swarmKinds)
            return;
        auto it = std::find_if(mobs.begin(), mobs.end(), [](const Enemy& m) { return !m.boss(); });
        if (it == mobs.end())
            return;
        mobs.erase(it);
    }
    auto& m = mobs.emplace_back();
    m.id = ++serial;
    m.kind = k;
    m.phase = rng.range(0, tau);
    m.p = p;
    m.period = 100 + rng.n(83);
    m.aim = (pos - p).unit();
    m.v = m.aim * m.spec().speed;
    float scale = 1.f + min(7.6f, seconds() * .00535f);
    if (m.boss())
        scale = k >= sovereign ? 1 : 5.8f + max(0, seconds() - 150) * .00725f;
    if (bloodMoon && k < sovereign)
        scale *= m.boss() ? 1.18f : 1.12f;
    m.total = m.hp = m.spec().hp * scale;
    stats.scanned |= 1u << k;
}
// Coordinated flights enter from beyond the camera. They hold station on
// their first pass, then break formation and use their species behaviour.
void Game::migration(bool reverse) {
    int zone = sector();
    if (zone >= 5 || boss() || nextBoss - tick < 12 * hz)
        return;
    constexpr array<const char*, 5> name = {"Silk tide", "Red express", "False signal", "Firestorm",
                                            "Whiteout"};
    float side = reverse ? -1.f : 1.f;
    Vec origin = pos + framing;
    auto formation = [&](int type, Vec p, Vec v, int duration) {
        if (mobs.size() >= maxMobs)
            return;
        spawn(type, origin + p);
        auto& unit = mobs.back();
        unit.v = v;
        unit.lockstep = duration;
    };
    if (zone == 0) {
        for (int i = -8; i <= 8; ++i) {
            for (float j : {-1.f, 1.f}) {
                formation(i % 4 ? 0 : 1, {59.f * i, j * (438 + std::abs(i) * 22.f)}, {side * 26, -j * 158},
                          154);
            }
        }
    } else if (zone == 1) {
        for (int i = -12; i <= 12; ++i) {
            if (i == 2 || i == -3)
                continue;
            float row = std::abs(i) * 16.f;
            for (float j : {-1.f, 1.f})
                formation(5, {j * (724 + row), 49.f * i}, {-j * 356, side * 23}, 139);
        }
    } else if (zone == 2) {
        for (int i = 0; i < 48; ++i) {
            Vec v = polar(i * tau / 48);
            formation(i % 3 ? 6 : 9, v * 764, v * -232 + v.perp() * (side * 58), 139);
        }
    } else if (zone == 3) {
        for (int i = -11; i <= 11; ++i)
            for (int j = 0; j < 3; ++j) {
                formation(j == 1 ? 3 : 7, {60.f * i + j * 25.f, side * (443.f + j * 102 + std::abs(i) * 9)},
                          Vec{-25, -246} * side, 110 + 18 * j);
            }
    } else {
        for (int i = -10; i <= 10; ++i)
            for (int j = 0; j < 4; ++j) {
                float lane = i > 0 ? 1 : -1;
                formation((i + j) % 3 ? 4 : 10, {i * 65.f + 30 * j, lane * (455.f + j * 82)},
                          {side * 72, -lane * 267}, 88 + j * 16);
            }
    }
    notice(name[zone], "SWARM ALERT   /   " + string(districts[zone]), ambientColors[zone], 110);
    sfx(Sound::Lock);
}
void Game::encounter() {
    if (finalAge >= 0)
        return;
    if (tick >= limitTick) {
        startFinal(false);
        return;
    }
    if (tick == sunTick) {
        // The final contract takes precedence even if an elite outlives its wave.
        std::erase_if(mobs, [](const Enemy& m) { return m.boss(); });
        darts.clear();
        fields.clear();
        spawn(sovereign, offscreen(-pi * .5f, 32));
        notice("MOTHMAN AURELIUS", "SOLAR CROWN   /   FINAL CONTRACT", 0xffbf40, 194);
        effect(Effect::NovaRing, pos, {}, 75, 705, 0xffb333);
        sfx(Sound::Alarm);
    } else if (tick >= nextBoss && tick < sunTick && !boss()) {
        int ordinal = (nextBoss / hz - 150) / 180;
        // Introduce the original cryptid first. Later sorties vary the
        // district match-ups but still show all four forms each rotation.
        int rotation = profile.runs == 0 ? 0 : int(hash32(seed) % 4);
        int k = swarmKinds + (ordinal + rotation) % 4;
        nextBoss += 180 * hz;
        spawn(k, offscreen(-pi * .5f + rng.range(-.56f, .56f)));
        auto& s = species[k];
        notice(s.name, fmt("CRYPTID %02d   /   %s", ordinal + 1, ordinal >= 4 ? "REMATCH" : "CONTACT"),
               s.color, 148);
        sfx(Sound::Alarm);
    }
    if (moonAge() >= 0)
        moonAttack();
    if (waveNo() != wave) {
        wave = waveNo();
        if (tick > 1 && tick % (300 * hz) == 0 && tick < sunTick) {
            notice(districts[sector()], "NEW SECTOR", ambientColors[sector()]);
            sfx(Sound::Reward);
        }
    }
    int local = tick % (hz * 300);
    if (local == hz * 68 || local == hz * 247)
        migration(local == hz * 247);
    if (tick >= nextRescue) {
        Vec place = pos + vel.unit().rot(rng.range(-1.4f, 1.4f)) * rng.range(217, 297);
        loot.push_back({Item::Friend, place, {}, 1, 0, false});
        effect(Effect::Warp, place, {}, 50, 49, 0xffc945);
        nextRescue += (35 + rng.n(14)) * hz;
        toast("Distress beacon  /  Heat Seeker", 0xffc446);
    }
    if (--spawnCD <= 0) {
        int unlocked = min(swarmKinds, 3 + (seconds() + 7) / 28);
        int count = 2 + rng.n(3) + min(10, seconds() / 152);
        float angle = rng.range(0, tau);
        // V formations and broad curtains alternate with unstructured swarms.
        int form = wave % 5;
        int lead = rng.n(unlocked);
        for (int i = 0; i < count; ++i) {
            int k = (form == 2 || form == 4) ? lead : rng.n(unlocked);
            float offset = i - (count - 1) * .5f;
            float a = angle + offset * .099f;
            if (form == 0)
                a = angle + tau * i / count;
            if (form == 3)
                a += pi * (i % 2);
            spawn(k, offscreen(a, form == 2 ? std::abs(offset) * 28 : rng.range(0, 45)));
        }
        float rate = 6.8f + min(seconds() * .022f, 32.f);
        rate *= .94f + .25f * std::sin(tick * .004f);
        if (wave % 5 == 4)
            rate *= 1.38f;
        if (tick >= sunTick)
            rate *= .83f;
        spawnCD = max(3, int(hz * count / rate));
    }
}
void Game::fan(Vec origin, Vec direction, int count, float spread, float speed, u32 color, float curl,
               int damage, float radius) {
    if (darts.size() >= 700)
        return;
    float start = count <= 1 ? 0 : -spread * .5f;
    float da = count <= 1 ? 0 : spread / (spread >= tau - .0001f ? count : count - 1);
    for (int i = 0; i < count; ++i) {
        Vec dir = direction.rot(start + da * i);
        darts.push_back({origin + dir * 6, dir * speed, 4 * hz, radius, color, curl, damage});
    }
    effect(Effect::Sparks, origin, {}, 14, 13, color);
}
void Game::danger(Hazard shape, Vec p, Vec b, int delay, int ttl, float radius, float damage, u32 color,
                  int tier) {
    if (fields.size() >= 250)
        return;
    fields.push_back({shape, p, b, 0, delay, ttl, radius, damage, color, tier});
}
void Game::moth(Enemy& m) {
    if (m.lockstep > 0) {
        --m.lockstep;
        return;
    }
    Vec delta = pos - m.p;
    float range = delta.len();
    auto to = delta.unit();
    float side = (m.id & 1) ? -1 : 1;
    auto across = to.perp() * side;
    float t = m.age * step;
    float speed = m.spec().speed * (1.f + min(.39f, tick * (.39f / sunTick)));
    Vec v = to * speed;
    if (m.period > 0)
        --m.period;
    switch (m.kind) {
        case 0:
            v += across * (34.f * std::sin(t * 3 + m.phase));
            break;
        case 1:
            v += across * (121.f * std::sin(t * 4.3f + m.phase));
            break;
        case 2:
            v = (to * .77f + across * .74f) * speed;
            break;
        case 3:
            if (range < 215)
                v *= 1.9f;
            break;
        case 4:
        case 6:
        case 11: {
            if (range < 358)
                v = (to * clamp((range - 230) * .009f, -1.f, 1.f) + across * .74f) * speed;
            if (m.period <= 0 && range < 438) {
                if (m.kind == 4)
                    fan(m.p, to, 3, .66f, 151, 0x86edff);
                if (m.kind == 6)
                    fan(m.p, to, 5, 1.34f, 140, 0xe638ff, .46f * side);
                if (m.kind == 11) {
                    auto d = (delta + vel * .34f).unit();
                    for (int i : {-1, 1})
                        fan(m.p + across * (13 * i), d, 2, .18f, 206, 0xff5d57, 0, 9);
                }
                m.period = 155 + (m.id % 59);
            }
            break;
        }
        case 5: {
            if (range < 354 && m.period <= 0 && !m.act) {
                m.aim = (delta + vel * .24f).unit();
                m.act = 62;
            }
            if (m.act > 0) {
                if (m.act > 28)
                    v = {};
                else
                    v = m.aim * 458;
                if (--m.act == 0)
                    m.period = 117;
            }
            break;
        }
        case 7:
            v += across * (66 * std::sin(t * 2));
            break;
        case 8:
            if (range < 270 && m.period <= 0) {
                danger(Hazard::Acid, m.p, {}, 39, 153, 46, 8, m.spec().color);
                m.period = 155;
            }
            v += across * (80 * std::sin(t * 5));
            break;
        case 9:
            v += across * (((m.age / 22) & 1) ? 145.f : -145.f);
            break;
        case 10:
            v *= 1.f + .82f * std::sin(t * 7 + m.phase);
            break;
        default:
            break;
    }
    if (range > 680)
        v += to * 62;
    if (m.slow > 0) {
        v *= .45f;
        --m.slow;
    }
    m.v = mix(m.v, v, m.act ? .41f : .145f);
}
void Game::cryptid(Enemy& m) {
    Vec delta = pos - m.p;
    float range = delta.len();
    Vec to = delta.unit();
    float t = m.age * step;
    float side = (m.id & 1) ? 1 : -1;
    Vec across = to.perp() * side;
    float speed = m.spec().speed;
    const u32 col = m.spec().color;
    if (m.kind == ender) {
        float ratio = float(finalAge) / deathTick;
        float distance = max(0.f, 315.f - 345.f * ratio);
        Vec desired = pos + polar(-pi / 2 + t * (.53f + ratio * .53f), distance);
        m.v = (desired - m.p).limit(240 + ratio * 270);
        if (finalAge > deathTick - 120)
            m.v = delta.limit(445) * 3;
        if (m.age % 89 == 1)
            fan(m.p, to, 14, tau, 129 + ratio * 103, col, side * .28f, 9, 6);
        if (m.age % 163 == 0)
            danger(Hazard::Aim, pos + vel * .18f, {}, 50, 13, 100 + 58 * ratio, 12, col);
        return;
    }
    bool sun = m.kind == sovereign;
    bool rage = m.hp < m.total * .53f;
    int cycle = (sun ? 155 : 205) - (rage ? 28 : 0);
    int a = m.age % cycle;
    float preferred = sun ? 259 : 216;
    Vec v =
        (to * clamp((range - preferred) / 117.f, -.82f, 1.42f) + across * (.64f + .19f * std::cos(t * 2))) *
        speed;
    if (range > 403)
        v = to * max(speed, range * .8f);
    if (m.age == 1 || m.age % cycle == 0)
        m.aim = (delta + vel * .32f).unit();
    if (bloodMoon && !sun && m.age % 165 == 82) {
        // The cryptid's shadow sets up a volley to meet a circling pilot.
        Vec echo = pos + to * 276;
        fan(echo, (pos + vel * .52f - echo).unit(), 11, 1.67f, 213, 0xff3052, side * .25f, 9, 6);
        effect(Effect::Ring, echo, {}, 44, 86, 0xff3052);
    }
    if (m.age > 56) {
        switch (m.kind - swarmKinds) {
            case 0:
                if (a == 63)
                    fan(m.p, to, rage ? 22 : 14, tau, 135, col, 0, 9, 6);
                if (a == 108)
                    m.aim = (delta + vel * .25f).unit();
                if (a > 108 && a < 143) {
                    m.act = 35 - (a - 108);
                    v = {};
                } else if (a >= 143 && a < 171) {
                    v = m.aim * 587;
                    m.act = 0;
                } else
                    m.act = 0;
                break;
            case 1:
                if (a == 29 || a == 112) {
                    for (int i : {-1, 1})
                        fan(m.p, to.rot(i * .84f), 6, 1.3f, 192, col, -i * .9f, 8, 6);
                }
                if (a % 64 == 9)
                    danger(Hazard::Acid, pos + vel * .33f, {}, 58, 153, rage ? 87 : 66, 10, col);
                break;
            case 2:
                if (a == 48 || a == 132) {
                    Vec b = pos + vel * .3f;
                    for (int i = 0; i < (rage ? 3 : 2); ++i) {
                        Vec r = polar(i * pi / (rage ? 3 : 2) + t * .3f, 656);
                        danger(Hazard::Rift, b - r, b + r, 55, 11, 17, 12, col);
                    }
                }
                if (a % 69 == 18)
                    fan(m.p, to, 7, 1.7f, 211, col);
                break;
            case 3:
                if (a % 13 == 0)
                    fan(m.p, polar(t * 2.51f), rage ? 6 : 4, tau, 156, col, side * .23f);
                if (a == 22 || a == 74 || a == 126)
                    danger(Hazard::Aim, pos + vel * .32f, {}, 56, 9, 88, 12, col);
                break;
            case 4:
                if (m.age % 19 == 0)
                    fan(m.p, polar(t * 1.83f), rage ? 10 : 7, tau, 154, col, .27f, 8, 6);
                if (a == 29 || a == 96) {
                    Vec b = pos + vel * .36f;
                    for (int i = -1; i <= 1; ++i)
                        danger(Hazard::Aim, b + across * (153 * i), {}, 58, 12, 69, 14, 0xff503e);
                }
                if (a == 68) {
                    Vec b = pos + vel * .23f;
                    for (int i = 0; i < (rage ? 3 : 1); ++i) {
                        Vec r = polar(i * pi / 3 + t * .49f, 646);
                        danger(Hazard::Rift, b - r, b + r, 64, 15, 18, 12, 0xffbe35);
                    }
                }
                if (!m.act && rage) {
                    m.act = 1;
                    notice("CORONA FLARE", "SOLAR CROWN   /   PHASE II", col, 145);
                    sfx(Sound::Alarm);
                }
                break;
            default:
                break;
        }
    }
    m.v = mix(m.v, v, .12f);
}
void Game::moveMobs() {
    // A soft separation force keeps tightly packed wings legible. Bursting
    // flyers can still cut through a flock. Resolve a third of the flock per tick.
    indexMobs();
    for (auto& m : mobs) {
        if (m.boss() || m.act > 0 || m.lockstep > 0 || (tick + m.id) % 3 != 0)
            continue;
        Vec push{};
        nearby(m.p, 49, [&](const Enemy& other) {
            if (m.id == other.id || other.boss())
                return;
            Vec diff = m.p - other.p;
            float gap = (m.rad() + other.rad()) * 1.16f;
            float d2 = diff.sq();
            if (d2 > 0.0001f && d2 < gap * gap)
                push += diff * (gap / std::sqrt(d2) - 1.f);
        });
        m.p += push.limit(17.f) * .21f;
    }
    for (auto& m : mobs) {
        ++m.age;
        if (m.flash)
            --m.flash;
        if (m.touch)
            --m.touch;
        if (m.stun > 0) {
            --m.stun;
            m.v = {};
        } else if (m.boss())
            cryptid(m);
        else
            moth(m);
        m.p += m.v * step;
        if (!m.boss() && (m.p - pos).sq() > sqr(1180)) {
            m.p = offscreen(rng.range(0, tau), 60);
            m.v = (pos - m.p).unit() * m.spec().speed;
            m.act = 0;
            m.lockstep = 0;
        }
        if (!m.touch && (pos - m.p).sq() < sqr(m.rad() + 10)) {
            takeDamage(m.spec().damage, m.spec().name);
            m.touch = 38;
            if (!m.boss()) {
                m.v = (m.p - pos).unit() * 385;
                m.slow = 32;
            }
        }
    }
}
} // namespace mf

namespace mf {
void Game::processFallen() {
    bool sunrise = false;
    for (auto& m : mobs) {
        if (m.live())
            continue;
        ++stats.kills;
        ++stats.chain;
        stats.bestChain = max(stats.bestChain, stats.chain);
        chainTtl = hz * 2;
        auto& spec = m.spec();
        stats.score += (m.boss() ? 5500 : (m.kind + 2) * 4) + min(60, stats.chain / 12);
        effect(Effect::Pop, m.p, m.v, m.boss() ? 68 : 24, m.rad() * 2.26f, spec.color);
        if (m.boss()) {
            ++stats.bosses;
            sunrise = m.kind == sovereign;
            // Observers see a consistent result even before the reaper is spawned.
            if (sunrise)
                stats.crowned = true;
            effect(Effect::Blast, m.p, {}, 49, 164, spec.color);
            effect(Effect::NovaRing, m.p, {}, 68, 626, spec.color);
            if (!sunrise) {
                notice("MOTHMAN DOWN", spec.name, 0x84ffd5, 142);
                sfx(Sound::Reward);
            }
            gainXP(35 + stats.bosses * 6);
            attract = hz * 5;
            heal(12);
            shield = min(36, shield + 6);
            shock = 19;
        } else {
            if (m.kind == 7 && !m.assisted && flight != strikeTick)
                fan(m.p, polar(m.phase), 7, tau, 102, 0xff5933, 0, 6);
            int amount = 1 + int(m.kind == 11 || m.kind == 7 || m.kind == 3) + 3 * int(rng.n(25) == 0);
            auto type = Item::Crystal;
            int roll = rng.n(1000);
            if (roll == 0)
                type = Item::Vacuum;
            else if (roll == 1 && rng.n(5) == 0)
                type = Item::Shield;
            else if (roll == 2 && rng.n(3) == 0)
                type = Item::Med;
            if (loot.size() < 740)
                loot.push_back({type, m.p, rng.dir() * 65, amount, 0, false});
            else
                gainXP(amount);
        }
        if (stats.kills == 1 || stats.kills == 100 || stats.kills % 1000 == 0) {
            if (stats.kills != 1)
                toast(fmt("%d moths down", stats.kills), 0xffbf47);
        }
        if (stats.chain == 100 || stats.chain == 500 || stats.chain % 2500 == 0) {
            toast(fmt("%d  /  Unbroken chain", stats.chain), 0x9ff3ff);
        }
    }
    std::erase_if(mobs, [](auto& m) { return !m.live(); });
    if (sunrise)
        startFinal(true);
}
void Game::moveHazards() {
    for (auto& d : darts) {
        if (d.ttl <= 0)
            continue; // Already intercepted by Quench or another beam.
        --d.ttl;
        if (d.curl != 0)
            d.v = d.v.rot(d.curl * step);
        float before = (d.p - pos).sq();
        d.p += d.v * step;
        float dist = (d.p - pos).sq();
        if (dist < sqr(10 + d.radius)) {
            d.ttl = 0;
            takeDamage(d.damage, "Moth fire");
            effect(Effect::Sparks, d.p, {}, 16, 19, d.color);
        } else if (dist < sqr(20 + d.radius) && dist > before &&
                   before <= ((d.p - d.v * (step * 2) - pos).sq())) {
            ++stats.grazes;
            stats.score += 5;
            effect(Effect::Ping, d.p, {}, 8, 11, 0xffffcc);
        }
        if (dist > sqr(968))
            d.ttl = 0;
    }
    std::erase_if(darts, [](auto& d) { return d.ttl <= 0; });
    // Effects can append more effects. Newborns start on the next tick.
    size_t current = fields.size();
    for (size_t i = 0; i < current; ++i) {
        auto f = fields[i];
        ++fields[i].age;
        int a = f.age - f.delay;
        if (a < 0)
            continue;
        float dist = (f.p - pos).sq();
        switch (f.type) {
            case Hazard::Aim:
            case Hazard::Acid:
                if (!a)
                    effect(Effect::Pulse, f.p, {}, 21, f.radius, f.color);
                if (!a && f.type == Hazard::Aim && f.tier == 1)
                    fan(f.p, polar(tick * .019f), 9, tau, 144, f.color, .28f, 9, 5);
                if (dist < sqr(f.radius + 5))
                    takeDamage(int(f.damage), f.type == Hazard::Aim ? "Moth flare" : "Corrosive pollen");
                break;
            case Hazard::Rift:
                if (!a)
                    effect(Effect::Beam, f.p, f.end, 18, f.radius * 1.4f, f.color);
                if (segdist2(pos, f.p, f.end) < sqr(f.radius + 8))
                    takeDamage(int(f.damage), "Sky rift");
                break;
            case Hazard::Mine:
                if (a % 3 == 0) {
                    auto* target = nearest(f.p, f.radius * .85f);
                    if (target || a + 3 >= f.duration) {
                        detonate(f.p, f.radius, f.damage, f.color);
                        fields[i].age = f.delay + f.duration;
                    }
                }
                break;
            case Hazard::Bomb:
                if (!a) {
                    detonate(f.p, f.radius, f.damage, f.color, f.tier);
                    if (f.tier >= 2)
                        for (int j = 0; j < 8; ++j)
                            spawnShot(Shot::Shrapnel, f.p, polar(tau * j / 8, 390), 38, f.damage * .42f, 6,
                                      f.color, 1, -1, 2);
                    if (f.tier >= 4)
                        danger(Hazard::Ember, f.p, {}, 2, 112, f.radius * .90f, f.damage * .13f, 0xff5934);
                    if (f.tier == 5)
                        danger(Hazard::Bomb, f.p, {}, 36, 1, f.radius * 1.24f, f.damage * .64f, 0xffef83, 0);
                }
                break;
            case Hazard::Well:
                nearby(f.p, f.radius + 30, [&](Enemy& m) {
                    Vec to = f.p - m.p;
                    if (to.sq() >= sqr(f.radius + m.rad()))
                        return;
                    if (!m.boss()) {
                        m.p += to.limit(138) * .035f;
                        m.slow = 12;
                    }
                    if (a % 13 == 0)
                        hurtMob(m, f.damage);
                });
                if (f.tier >= 2 && a % 5 == 0) {
                    for (auto& d : darts)
                        if ((f.p - d.p).sq() < sqr(f.radius * .73f))
                            d.ttl = 0;
                }
                if (a == f.duration - 1 && f.tier >= 3)
                    detonate(f.p, f.radius, f.damage * 4, f.color);
                break;
            case Hazard::Flare:
            case Hazard::Ember:
                if (a % 14 == 0) {
                    nearby(f.p, f.radius + 68, [&](Enemy& m) {
                        if ((m.p - f.p).sq() < sqr(f.radius + m.rad()))
                            hurtMob(m, f.damage);
                    });
                    if (f.type == Hazard::Flare) {
                        effect(Effect::Beam, f.p - Vec{38, 580}, f.p, 16, 24, f.color);
                        if (!a && f.tier >= 4)
                            for (int j = 0; j < 12; ++j)
                                spawnShot(Shot::Petal, f.p, polar(j * tau / 12, 342), 45,
                                          f.damage * (25.f / 35.f), 8, f.color, f.tier, -1, 2);
                        if (f.tier >= 2)
                            for (int k = 0; k < 4; ++k)
                                beam(f.p, f.p + polar(a * .017f + k * pi * .5f, 185), 9, f.damage * .52f,
                                     f.color);
                    }
                }
                break;
        }
    }
    std::erase_if(fields, [](auto& f) { return f.age >= f.delay + f.duration; });
}
} // namespace mf

namespace mf {
// A broken Crown unlocks alternate Blood Moon sorties. Each incursion is a
// ten-second set piece. The next one rotates to a different escape problem.
void Game::moonAttack() {
    int age = moonAge(), pattern = moonPattern();
    if (age < 0)
        return;
    constexpr u32 red = 0xff3052;
    constexpr array<const char*, 3> names = {"Scarlet loom", "Red eclipse", "Starfall"};
    constexpr array<const char*, 3> hints = {"Slip between the crossing threads", "Find the gap in the ring",
                                             "Outrun the falling stars"};
    if (!age) {
        moonOrigin = pos;
        notice(names[pattern], hints[pattern], 0xff788a, 163);
        sfx(Sound::Alarm);
    }
    if (age < 36)
        return;
    float turn = float(seed % 44u) * .071f + sector() * .32f;
    if (pattern == 0) {
        // Diagonal combs alternate, leaving lanes of clear deck between beams.
        int phase = (age - 36) / 95;
        if ((age - 36) % 95 || phase >= 6)
            return;
        Vec dir = polar(turn + (phase % 2) * pi * .5f + phase * .115f);
        Vec base = pos + vel * .23f;
        for (int i = -2; i <= 2; ++i) {
            Vec p = base + dir.perp() * (128 * i);
            danger(Hazard::Rift, p - dir * 740, p + dir * 740, 51, 19, 16, 13, red);
        }
        int side = (phase % 2 ? -1 : 1);
        Vec source = base + dir * (side * 314);
        fan(source, -dir * side, 9, 1.5f, 227, red, .18f * side, 9, 6);
    } else if (pattern == 1) {
        // Inward rings deliberately leave opposing arcs open. Small
        // offsets stop the remaining shots from piling into one pixel.
        int phase = (age - 36) / 108;
        if ((age - 36) % 108 || phase >= 5)
            return;
        Vec hub = pos + vel * .37f;
        float sign = phase % 2 ? 1.f : -1.f;
        for (int i = 0; i < 40; ++i) {
            if ((i + 2) % 20 < 5)
                continue;
            Vec dir = polar(turn + phase * .92f + tau * i / 40);
            fan(hub + dir * 370, -dir.rot(.31f * sign), 1, 0, 211, red, -.11f * sign, 10, 6);
        }
        danger(Hazard::Aim, hub, {}, 75, 19, 68, 14, red);
    } else {
        // Chase the pilot's projected path with paired impacts. A hit
        // also casts a flower of slower shots from the impact point.
        if ((age - 36) % 30 || age >= 505)
            return;
        Vec p = pos + vel * .35f;
        danger(Hazard::Aim, p, {}, 51, 11, 76, 12, red, 1);
        Vec twin = p + polar(turn + age * .057f, 159);
        danger(Hazard::Aim, twin, {}, 74, 11, 63, 12, red, 1);
    }
}
} // namespace mf
