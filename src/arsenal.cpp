// SPDX-License-Identifier: MPL-2.0
#include "sim.hpp"

namespace mf {
const array<Blueprint, weaponCount> blueprints = {
    {{"Kiss & Tell",
      0xff5949,
      "HOMING MISSILE",
      {{{"Love letter", "Hunt a target with a guided rocket."},
        {"Twin hearts", "Fire a second rocket in a fork."},
        {"Pinata", "Blast six splinters out of each hit."},
        {"Blind date", "Launch a second pair over your shoulder."},
        {"Heartbreaker", "Leave a burning heart at each impact."}}}},
     {"Dear Mothman",
      0xffa133,
      "ICBM",
      {{{"Special delivery", "Drop an ICBM on the densest swarm."},
        {"Return address", "Throw shrapnel in eight directions."},
        {"Double postage", "Mark a second site for a delayed strike."},
        {"Scorched earth", "Leave a burning crater under each hit."},
        {"Final notice", "A wider second blast hits each crater."}}}},
     {"Halo Saw",
      0x35f5dc,
      "RETURNING BLADES",
      {{{"Boomerang", "Throw two blades that slice back home."},
        {"Backspin", "Launch a twin set behind you."},
        {"Shaved ice", "Chill every enemy the blades cut."},
        {"Crown guard", "Add two close orbiting blades."},
        {"Shatterpoint", "Burst into shards as each blade turns."}}}},
     {"Short Fuse",
      0xe976ff,
      "CHAIN LIGHTNING",
      {{{"Live wire", "Chain lightning across four targets."},
        {"Feedback", "Bounce the last bolt back to the first."},
        {"Hotline", "Call down a second arc from above."},
        {"Blackout", "Slow and stun the entire chain."},
        {"Catastrophe", "The last link explodes in a plasma ring."}}}},
     {"Blue Shift",
      0x5cb5ff,
      "RAIL CANNON",
      {{{"Needle", "Punch through an entire line of moths."},
        {"Recoil", "Fire a rear rail through your wake."},
        {"Split spectrum", "Split each rail into a trident."},
        {"Quench", "Rail shots erase bullets in their path."},
        {"Crossfire", "Fire a second trident at right angles."}}}},
     {"Hot Gossip",
      0xff7844,
      "COMET FAN",
      {{{"Spitfire", "Spit a fan of five flaming comets."},
        {"Aftertaste", "Comets burst into pools of fire."},
        {"Rumor mill", "Seed a second fan facing backward."},
        {"Heatwave", "Comets pass through their first victim."},
        {"Wildfire", "Surround yourself in a pinwheel of fire."}}}},
     {"Fan Club",
      0xffcf4f,
      "HEAT SEEKER HQ",
      {{{"Call sign", "A wing drone strafes the nearest pack."},
        {"Plus one", "Launch a second flanking drone."},
        {"Supply drop", "Drones lay mines along the route."},
        {"Red carpet", "Drones cross-link with a cutting beam."},
        {"Meet & greet", "Add a heavy drone firing homing rockets."}}}},
     {"Void Crush",
      0xc389ff,
      "GRAVITY CANNON",
      {{{"Sinkhole", "Drag a crowd into a gravity well."},
        {"Event horizon", "Swallow bullets near the core."},
        {"Big crunch", "Collapse each well into a shockwave."},
        {"Binary star", "Pull enemies into a pair of wells."},
        {"Tidal force", "Split the sky between the two wells."}}}},
     {"Buzzkill",
      0xffdf42,
      "SWARM MISSILES",
      {{{"Nest", "Release three hunting wasp missiles."},
        {"Pollination", "Wasps bounce between targets."},
        {"Worker bees", "Launch a second swarm to the rear."},
        {"Sting", "Lace each impact with electric arcs."},
        {"Queen bee", "The lead wasp scatters a brood of darts."}}}},
     {"First Light",
      0xffe28a,
      "ORBITAL ARTILLERY",
      {{{"Sunspot", "Call a solar lance onto a crowd."},
        {"Solar wind", "Spin four rays around the impact."},
        {"Eclipse", "Add a second sun on the opposite flank."},
        {"Daybreak", "Rain a halo of bolts from the blast."},
        {"High noon", "Bring a third sun down on your trail."}}}}}};
const Upgrade& upgrade(int w, int tier) {
    if (tier <= 5)
        return blueprints[w].ranks[max(0, tier - 1)];
    static const array<Upgrade, weaponCount> signatures = {
        {{"Cupid's ring", "Launch a halo of five hunting missiles."},
         {"Express mail", "Carpet bomb a line of three targets."},
         {"Saw ballet", "Spin six blades out in opposing arcs."},
         {"Starstruck", "Trace a five-point electric star."},
         {"Dead center", "Cross four rails on the nearest target."},
         {"Crush", "Send up a heart of twenty comets."},
         {"Standing ovation", "Focus three drone beams on one moth."},
         {"Implosion", "Pull a ring of shards into one point."},
         {"The ambush", "Send seven wasps in from the rim."},
         {"Sundial", "Strike six times around a solar clock."}}};
    if (tier == 6)
        return signatures[w];
    static const array<Upgrade, 4> mods = {{{"Tripwire", "Plant extra proximity mines on the run."},
                                            {"Flashover", "Add lightning strikes between enemies."},
                                            {"Escort", "Send extra homing rockets off the flanks."},
                                            {"Starburst", "Add a radial volley to the weapon."}}};
    return mods[(tier - 7) % 4];
}
void Game::indexMobs() {
    grid.fill(-1);
    for (size_t i = 0; i < mobs.size(); ++i) {
        auto p = mobs[i].p;
        int k = cellY(p.y) * cols + cellX(p.x);
        links[i] = grid[k];
        grid[k] = int(i);
    }
}
Enemy* Game::nearest(Vec p, float r, int exclude) {
    float best = r * r;
    Enemy* found = nullptr;
    auto compare = [&](Enemy& m) {
        if (m.id == exclude || !m.live())
            return;
        float d = (p - m.p).sq();
        if (d < best) {
            found = &m;
            best = d;
        }
    };
    if (r >= 395 || mobs.size() < 12) {
        for (auto& m : mobs)
            compare(m);
    } else
        nearby(p, r, compare);
    return found;
}
Enemy* Game::findMob(int id) {
    if (id < 0)
        return nullptr;
    for (auto& m : mobs)
        if (m.id == id && m.live())
            return &m;
    return nullptr;
}
int Game::clusterTarget(float maxRange) {
    int best = -1;
    float high = -100.f;
    int strideCount = max(1, int(mobs.size() / 30));
    for (int i = 0; i < int(mobs.size()); i += strideCount) {
        auto& m = mobs[i];
        if (!m.live() || (m.p - pos).sq() > sqr(maxRange))
            continue;
        float score = (m.boss() ? 11.f : 0.f) - (m.p - pos).len() * .003f;
        nearby(m.p, 137, [&](Enemy& other) {
            if ((other.p - m.p).sq() < sqr(137))
                score += 1;
        });
        if (score > high) {
            high = score;
            best = i;
        }
    }
    return best;
}
void Game::hurtMob(Enemy& m, float damage) {
    if (!m.live() || m.kind == ender)
        return;
    if (!m.boss()) {
        Vec d = m.p - pos - framing;
        if (std::abs(d.x) > 616 || std::abs(d.y) > 337)
            return;
    }
    if (m.flash < 2) {
        m.flash = 6;
        effect(Effect::Sparks, m.p, m.v, 13, 11, m.spec().color);
    }
    m.hp -= damage;
}
void Game::detonate(Vec p, float r, float damage, u32 color, int tier) {
    nearby(p, r + 72, [&](Enemy& m) {
        if ((m.p - p).sq() < sqr(r + m.rad()))
            hurtMob(m, damage);
    });
    effect(Effect::Blast, p, {}, r > 80 ? 31 : 18, r, color);
    if (r >= 90) {
        shock = max(shock, 9);
        effect(Effect::Ring, p, {}, 28, r * 1.22f, color);
        sfx(Sound::Impact);
    } else
        sfx(Sound::Burst);
    if (tier > 0)
        effect(Effect::NovaRing, p, {}, 43, r * 1.38f, 0xffbd46);
}
void Game::beam(Vec a, Vec b, float w, float damage, u32 color, bool plasma) {
    for (auto& m : mobs)
        if (m.live() && segdist2(m.p, a, b) < sqr(w + m.rad()))
            hurtMob(m, damage);
    if (plasma)
        for (auto& d : darts)
            if (segdist2(d.p, a, b) < sqr(w + 15))
                d.ttl = 0;
    effect(Effect::Beam, a, b, 14, w, color);
}
void Game::spawnShot(Shot type, Vec p, Vec v, int ttl, float damage, float radius, u32 color, int tier,
                     int target, int pierce, float phase) {
    if (shots.size() >= 580)
        return;
    shots.push_back({type, p, v, damage, radius, ttl, 0, pierce, tier, target, -1, color, phase});
}
Vec Game::fighter(int wing) const {
    float along = flight * 16.f - 1000 - std::abs(wing) * 136;
    return flightOrigin + flightDir * along + flightDir.perp() * (wing * 134.f);
}
void Game::supportRun() {
    if (flight < 0)
        return;
    if (++flight >= sortieTicks) {
        flight = -1;
        return;
    }
    if (flight == 18)
        sfx(Sound::Flyby);
    if (flight != 40 && flight != 58 && flight != 76)
        return;
    for (int wing = -1; wing <= 1; ++wing) {
        Vec jet = fighter(wing);
        if (auto* target = nearest(jet + flightDir * 141, 665)) {
            for (int side : {-1, 1}) {
                Vec rail = jet + flightDir.perp() * (side * 26.f);
                Vec v = flightDir.rot(.22f * side);
                spawnShot(Shot::Missile, rail, v * 441, 122, 74, 11, 0xffc444, 3, target->id);
            }
        }
    }
    sfx(Sound::Volley);
}
void Game::fireWeapons() {
    supportRun();
    auto* near = nearest(pos, 301);
    if (!near)
        return;
    aim = (near->p - pos).unit();
    for (int k = 0; k < slotCount; ++k) {
        int w = slots[k];
        auto& m = mounts[w];
        if (--m.cooldown <= 0) {
            Enemy* target = near->live() ? near : nearest(pos, 308);
            if (!target) {
                m.cooldown = 0;
                continue;
            }
            if (w == Nova || w == Vortex || w == Flare) {
                int idx = clusterTarget(342);
                if (idx >= 0)
                    target = &mobs[idx];
            }
            discharge(w, m, *target);
            if (!recoil)
                recoil = 8;
            ++m.bursts;
        }
        if (m.rank > 5 && --m.aux <= 0)
            overdrive(w, m);
    }
    if (allyCount && --escortCD <= 0) {
        escortCD = 53;
        for (int i = 0; i < allyCount; ++i) {
            Vec origin = friendPos(i);
            auto* t = nearest(origin, 288);
            if (!t)
                continue;
            Vec dir = (t->p - origin + t->v * .13f).unit();
            spawnShot(Shot::Needle, origin, dir * 525, 52, 24, 6, 0xffd456, 1, t->id, 2);
            effect(Effect::Sparks, origin, {}, 9, 7, 0xffb133);
        }
    }
}
// Each sixth rank gets a separate attack pattern. These have their own
// cadence so that a fast weapon cannot drown out every other signature.
void Game::overdrive(int w, Mount& mount) {
    int mods = mount.rank - 6;
    u32 col = blueprints[w].color;
    mount.aux = 139 + 7 * w;
    auto* target = nearest(pos, 455);
    Vec focal = target ? target->p : pos + aim * 198;
    float shift = tick * .081f;
    switch (w) {
        case Salvo:
            for (int j = 0; j < 5; ++j) {
                Vec launch = pos + polar(tau * j / 5 + shift, 113);
                spawnShot(Shot::Missile, launch, (launch - pos).perp() * 3, 126, 29, 8, col, 1);
                effect(Effect::Ring, launch, {}, 16, 24, col);
            }
            sfx(Sound::Volley);
            break;
        case Nova:
            for (int j = -1; j <= 1; ++j) {
                Vec p = focal + aim.perp() * (114 * j);
                danger(Hazard::Bomb, p, {}, 24 + 7 * j, 1, 88, 63, col, 0);
            }
            sfx(Sound::Lock);
            break;
        case Razor:
            for (int j = 0; j < 6; ++j) {
                spawnShot(Shot::Disc, pos, polar(tau * j / 6 + shift, 533), 96, 19, 15, col, 3, -1, 17,
                          j % 2 ? 1 : -1);
            }
            sfx(Sound::Saw);
            break;
        case Circuit:
            for (int j = 0; j < 5; ++j) {
                Vec a = pos + polar(shift + j * tau / 5, 260);
                Vec b = pos + polar(shift + (j + 2) * tau / 5, 260);
                beam(a, b, 4, 44, col);
                effect(Effect::Arc, a, b, 17, 4, col);
            }
            sfx(Sound::Arc);
            break;
        case Lance:
            for (int j = 0; j < 4; ++j) {
                Vec start = focal + polar(shift + j * pi * .5f, 284);
                beam(start, focal + (focal - start) * .54f, 5, 17, col);
            }
            sfx(Sound::Beam);
            break;
        case Comet:
            // Parameterise a heart in velocity space.
            for (int j = 0; j < 20; ++j) {
                float a = j * tau / 20;
                float x = std::sin(a);
                Vec v{16 * x * x * x,
                      -13 * std::cos(a) + 5 * std::cos(2 * a) + 2 * std::cos(3 * a) + std::cos(4 * a)};
                spawnShot(Shot::Fireball, pos, v * 21, 75, 15, 8, col, 1);
            }
            sfx(Sound::Burst);
            break;
        case Beacon:
            for (int j = 0; j < 3; ++j) {
                Vec start = pos + polar(tick * .043f + j * 2.7f, 114);
                beam(start, focal, 6, 32, col, true);
                effect(Effect::Ring, start, {}, 18, 42, col);
            }
            sfx(Sound::Ping);
            break;
        case Vortex:
            for (int j = 0; j < 14; ++j) {
                Vec out = polar(j * tau / 14 + shift);
                spawnShot(Shot::Petal, focal + out * 197, out * -366, 36, 11, 8, col, 1, -1, 2);
            }
            effect(Effect::Pulse, focal, {}, 51, 197, col);
            break;
        case Hive:
            for (int j = 0; j < 7; ++j) {
                Vec p = pos + polar(tau * j / 7 + shift, 233);
                spawnShot(Shot::Wasp, p, (focal - p).unit() * 420, 101, 18, 7, col, 2, -1, 2, 1);
                effect(Effect::Sparks, p, {}, 16, 21, col);
            }
            sfx(Sound::Volley);
            break;
        case Flare:
            for (int j = 0; j < 6; ++j) {
                Vec p = pos + polar(tau * j / 6 + shift, 205);
                danger(Hazard::Flare, p, {}, 6 + j * 6, 29, 68, 13, col, 1);
            }
            sfx(Sound::Beam);
            break;
        default:
            break;
    }
    // Later drafts stack additional hardware in a four-step cycle.
    if (mods >= 1)
        for (int j = 0; j < min(5, 1 + (mods - 1) / 4); ++j)
            danger(Hazard::Mine, pos - steering * (58 * j), {}, 11, 252, 90, 67, col);
    if (mods >= 2) {
        auto* t = nearest(pos, 518);
        for (int j = 0; t && j < min(12, 3 + (mods - 2) / 4); ++j) {
            auto* nx = nearest(t->p, 287, t->id);
            effect(Effect::Arc, t->p, nx ? nx->p : pos, 15, 5, col);
            hurtMob(*t, 38);
            t = nx;
        }
    }
    if (mods >= 3)
        for (int j = 0; j < min(9, 2 + (mods - 3) / 4); ++j)
            spawnShot(Shot::Missile, pos, aim.perp().rot(j * pi + .35f * j) * 212, 122, 48 + mods * 3, 9, col,
                      2);
    if (mods >= 4) {
        int petals = min(24, 6 + 2 * ((mods - 4) / 4));
        for (int j = 0; j < petals; ++j)
            spawnShot(Shot::Petal, pos, polar(shift + j * tau / petals, 376), 72, 33, 7, col, 1, -1, 2);
    }
}
void Game::discharge(int w, Mount& mount, Enemy& target) {
    const int r = min(5, mount.rank);
    u32 c = blueprints[w].color;
    Vec dir = (target.p - pos).unit();
    float amp = 1.f + .135f * (r - 1) + .07f * max(0, mount.rank - 5);
    if (profile.mastery[w] >= 5)
        amp *= 1.08f;
    int burst = mount.bursts;
    switch (w) {
        case Salvo:
            mount.cooldown = 21;
            for (int j = 0; j < (r >= 4 ? 4 : r >= 2 ? 2 : 1); ++j) {
                float a = (j >= 2 ? pi : 0) + (r > 1 ? (j % 2 ? .66f : -.66f) : .1f);
                spawnShot(Shot::Missile, pos + dir * 17, dir.rot(a) * 308, 131, 29 * amp, 9, c, r, target.id);
            }
            sfx(Sound::Volley);
            break;
        case Nova: {
            mount.cooldown = 75;
            auto mark = [&](Vec p, int wait) {
                danger(Hazard::Bomb, p, {}, wait, 1, 149, 93 * amp, c, r);
                effect(Effect::Rocket, pos, pos - Vec{0, 426}, 23, 26, c);
            };
            Vec p = target.p + target.v * .42f;
            mark(p, 30);
            if (r >= 3) {
                auto* second = nearest(pos - dir * 290, 545, target.id);
                mark(second ? second->p + second->v * .42f : p + dir.perp() * 125, 50);
            }
            sfx(Sound::Lock);
            break;
        }
        case Razor:
            mount.cooldown = 46;
            for (int j = 0; j < (r >= 2 ? 4 : 2); ++j) {
                float side = j % 2 ? 1 : -1;
                auto d = dir.rot(j >= 2 ? pi : 0);
                spawnShot(Shot::Disc, pos, d * 598, 95, 34 * amp, 18, c, r, -1, 24, side);
            }
            if (r >= 4 && burst % 2 == 0)
                for (int j = 0; j < 2; ++j)
                    spawnShot(Shot::Satellite, pos, {}, 92, 35 * amp, 18, c, r, -1, 64, j * pi);
            sfx(Sound::Saw);
            break;
        case Circuit: {
            mount.cooldown = 37;
            for (int l = 0; l < (r >= 3 ? 2 : 1); ++l) {
                Enemy* first = l ? nearest(pos - dir * 280, 550, target.id) : &target;
                if (!first)
                    continue;
                auto* enemy = first;
                int prev = -1;
                Vec at = l ? enemy->p - Vec{66, 470} : pos;
                for (int j = 0; enemy && j < 4 + r / 2; ++j) {
                    effect(Effect::Arc, at, enemy->p, 16, 6, c);
                    at = enemy->p;
                    hurtMob(*enemy, 29 * amp);
                    if (r >= 4 && !enemy->boss()) {
                        enemy->slow = 85;
                        enemy->v = {};
                    }
                    auto* next = nearest(at, 222, enemy->id);
                    if (next && next->id == prev)
                        break;
                    prev = enemy->id;
                    enemy = next;
                }
                if (r >= 2) {
                    effect(Effect::Arc, at, first->p, 16, 4, c);
                    hurtMob(*first, 23 * amp);
                }
                if (r >= 5)
                    detonate(at, 79, 39 * amp, c);
            }
            sfx(Sound::Arc);
            break;
        }
        case Lance:
            mount.cooldown = 26;
            for (int j = 0; j < (r >= 5 ? 4 : r >= 2 ? 2 : 1); ++j) {
                auto d = dir.rot((j & 1) * pi + (j / 2) * pi * .5f);
                beam(pos, pos + d * 787, 8, 45 * amp, c, r >= 4);
                if (r >= 3)
                    for (int k : {-1, 1})
                        beam(pos, pos + d.rot(.18f * k) * 678, 4, 25 * amp, c, r >= 4);
            }
            sfx(Sound::Beam);
            break;
        case Comet:
            mount.cooldown = 37;
            for (int j = 0; j < (r >= 5 ? 17 : r >= 3 ? 10 : 5); ++j) {
                float a = r >= 5 ? tau * j / 17.f : (j % 5 - 2) * .238f + (j >= 5 ? pi : 0);
                Vec v = dir.rot(a) * 436;
                spawnShot(Shot::Fireball, pos, v, 71, 27 * amp, 11, c, r, -1, r >= 4 ? 2 : 1, j);
            }
            sfx(Sound::Burst);
            break;
        case Beacon: {
            mount.cooldown = 28;
            Vec first{};
            for (int j = 0; j < (r >= 5 ? 3 : r >= 2 ? 2 : 1); ++j) {
                Vec orig = pos + polar(tick * .043f + j * 2.7f, 114);
                if (j == 0)
                    first = orig;
                if (r >= 4 && j == 1)
                    beam(first, orig, 7, 32 * amp, c);
                if (r >= 3 && burst % 4 == 0)
                    danger(Hazard::Mine, orig, {}, 14, 213, 102, 68 * amp, c);
                auto* t = nearest(orig, 675);
                if (!t)
                    continue;
                Vec d = (t->p - orig + t->v * .14f).unit();
                if (j == 2)
                    spawnShot(Shot::Missile, orig, d * 261, 120, 34 * amp, 9, c, 3, t->id);
                else
                    for (int k = -1; k <= 1; ++k)
                        spawnShot(Shot::Needle, orig, d.rot(k * .14f) * 579, 70, 23 * amp, 9, c, r, t->id, 2);
            }
            sfx(Sound::Ping);
            break;
        }
        case Vortex: {
            mount.cooldown = 90;
            Vec p = target.p + target.v * .21f;
            danger(Hazard::Well, p, {}, 4, 110, 147, 26 * amp, c, r);
            if (r >= 4) {
                Vec o = pos - dir * 168;
                danger(Hazard::Well, o, {}, 4, 110, 138, 23 * amp, c, r);
                if (r >= 5)
                    beam(p, o, 19, 90 * amp, c, true);
            }
            sfx(Sound::Arc);
            break;
        }
        case Hive:
            mount.cooldown = 36;
            for (int j = 0; j < (r >= 3 ? 6 : 3); ++j) {
                Vec v = dir.rot((j % 3 - 1) * 1.05f + (j >= 3 ? pi : 0)) * 263;
                spawnShot(Shot::Wasp, pos, v, 132, 23 * amp, 8, c, r, target.id, r >= 2 ? 3 : 1, j);
            }
            sfx(Sound::Volley);
            break;
        case Flare: {
            mount.cooldown = 82;
            auto p = target.p + target.v * .35f;
            danger(Hazard::Flare, p, {}, 17, 87, 114, 35 * amp, c, r);
            if (r >= 3)
                danger(Hazard::Flare, pos - dir * 182, {}, 24, 74, 103, 29 * amp, c, r);
            if (r >= 4)
                for (int j = 0; j < 12; ++j)
                    spawnShot(Shot::Petal, p, polar(j * tau / 12, 342), 45, 25 * amp, 8, c, r, -1, 2);
            if (r >= 5)
                danger(Hazard::Flare, pos - steering * 75, {}, 32, 84, 98, 33 * amp, c, r);
            sfx(Sound::Beam);
            break;
        }
        default:
            break;
    }
}
} // namespace mf

namespace mf {
void Game::moveShots() {
    // Work on a copy because a detonation may append fragments to the same vector.
    size_t n = shots.size();
    for (size_t i = 0; i < n; ++i) {
        Ammo a = shots[i];
        ++a.age;
        int r = a.tier;
        Vec prev = a.p;
        bool seek = a.type == Shot::Missile || a.type == Shot::Wasp;
        bool blade = a.type == Shot::Disc || a.type == Shot::Satellite;
        if (seek) {
            auto* t = findMob(a.target);
            if (!t || t->id == a.last) {
                t = nearest(a.p, 432, a.last);
                a.target = t ? t->id : -1;
            }
            if (t) {
                Vec goal = (t->p - a.p + t->v * .028f).unit();
                float speed = a.type == Shot::Missile ? 477.f : 542.f;
                a.v = mix(a.v, goal * speed, a.age < 9 ? .13f : .235f);
            }
            if (a.age % 3 == 0)
                effect(Effect::Streak, a.p, a.v, 12, 5, a.color);
        } else if (a.type == Shot::Fireball) {
            if (r >= 5)
                a.v = a.v.rot(.014f);
            if (a.age % 3 == 0)
                effect(Effect::Streak, a.p, a.v, 14, 8, a.color);
        } else if (a.type == Shot::Needle && a.age < 23) {
            if (auto* t = findMob(a.target))
                a.v = mix(a.v, (t->p - a.p).unit() * 574, .095f);
        }
        if (blade) {
            if (a.type == Shot::Satellite) {
                a.p = pos + polar(tick * .106f + a.phase, 93);
            } else {
                if (a.age < 34)
                    a.v = a.v.rot(.021f * a.phase);
                else
                    a.v = mix(a.v, (pos - a.p).unit() * 622, .175f);
                a.p += a.v * step;
                if (a.age == 34 && r >= 5)
                    for (int j = 0; j < 7; ++j)
                        spawnShot(Shot::Shrapnel, a.p, polar(j * tau / 7, 340), 31, 24, 5, a.color, 1);
                if (a.age > 45 && (a.p - pos).sq() < sqr(21))
                    a.life = 0;
            }
            if (a.age % 10 == 0)
                a.last = -1;
            if (a.age % 2 == 0)
                effect(Effect::Streak, a.p, (a.p - prev) * hz, 10, 5, a.color);
        } else
            a.p += a.v * step;
        if (a.life > 0)
            nearby(a.p, a.radius + 84, [&](Enemy& m) {
                if (a.life <= 0 || m.id == a.last || segdist2(m.p, prev, a.p) > sqr(m.rad() + a.radius))
                    return;
                a.last = m.id;
                if (blade && r >= 3 && !m.boss())
                    m.slow = 64;
                if (a.type == Shot::Missile) {
                    detonate(a.p, 60, a.damage, a.color);
                    if (r >= 3)
                        for (int j = 0; j < 6; ++j)
                            spawnShot(Shot::Shrapnel, a.p, polar(tau * j / 6, 313), 25, a.damage * .52f, 6,
                                      a.color, 1);
                    if (r >= 5)
                        danger(Hazard::Ember, a.p, {}, 1, 79, 42, a.damage * .22f, a.color);
                } else {
                    hurtMob(m, a.damage);
                    if (a.type == Shot::Fireball && r >= 2)
                        danger(Hazard::Ember, m.p, {}, 1, 62, 43, a.damage * .35f, a.color);
                    if (a.type == Shot::Wasp) {
                        auto* t = nearest(a.p, 298, m.id);
                        if (t) {
                            a.v = (t->p - a.p).unit() * 452;
                            a.target = t->id;
                            if (r >= 4) {
                                effect(Effect::Arc, a.p, t->p, 12, 3, a.color);
                                hurtMob(*t, a.damage * .66f);
                            }
                        }
                        if (r >= 5 && a.phase == 0) {
                            a.phase = -1;
                            for (int j = 0; j < 9; ++j)
                                spawnShot(Shot::Shrapnel, a.p, polar(j * tau / 9, 320), 34, 29, 5, a.color,
                                          1);
                        }
                    }
                }
                if (--a.pierce <= 0)
                    a.life = 0;
            });
        shots[i] = a;
    }
    std::erase_if(shots, [this](auto& a) { return a.life <= a.age || (a.p - pos).sq() > sqr(942); });
}
} // namespace mf
