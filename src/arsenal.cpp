// SPDX-License-Identifier: MPL-2.0
#include "sim.hpp"
#include <span>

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
    static const array<Upgrade, 4> mods = {{{"Tripwire", "Drop proximity mines behind you."},
                                            {"Flashover", "Chain lightning on each overdrive."},
                                            {"Escort", "Add homing rockets to overdrive."},
                                            {"Starburst", "Add a radial volley to overdrive."}}};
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
static bool inDamageArea(const Game& game, const Enemy& m) {
    const Vec d = m.p - game.pos - game.framing;
    return m.boss() || (std::abs(d.x) <= 616 && std::abs(d.y) <= 337);
}
void Game::hurtMob(Enemy& m, float damage) {
    if (!m.live() || m.kind == ender)
        return;
    if (!inDamageArea(*this, m))
        return;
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
    effect(Effect::Ring, p, {}, r >= 90 ? 28 : 14, r, friendlyBlue);
    if (r >= 90) {
        shock = max(shock, 9);
        sfx(Sound::Impact);
    } else
        sfx(Sound::Burst);
    if (tier > 0)
        effect(Effect::NovaRing, p, {}, 43, r, friendlyBlue);
}
void Game::beam(Vec a, Vec b, float w, float damage, bool plasma) {
    for (auto& m : mobs)
        if (m.live() && segdist2(m.p, a, b) < sqr(w + m.rad()))
            hurtMob(m, damage);
    if (plasma)
        for (auto& d : darts)
            if (segdist2(d.p, a, b) < sqr(w + 15))
                d.ttl = 0;
    effect(Effect::Beam, a, b, 14, w, friendlyBlue);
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
    // Jet trails are cosmetic. Resolve the payload once, as the lead jet
    // crosses the deck, without projectile caps or stacked boss hits.
    if (flight == 40) {
        for (int wing = -1; wing <= 1; ++wing)
            for (int side : {-1, 1}) {
                Vec rail = fighter(wing) + flightDir.perp() * (side * 26.f);
                effect(Effect::Rocket, rail, pos + framing + Vec{side * 319.f, wing * 213.f}, 23, 28, 0xffc444);
            }
        sfx(Sound::Volley);
    }
    if (flight != strikeTick)
        return;
    // One supply drop per flight, beyond passive pickup range even at full mastery.
    Vec supply = pos + Vec{flightDir.x < 0 ? -288.f : 288.f, 0};
    loot.push_back({Item::Med, supply, {}, 1, 0, false});
    effect(Effect::Ring, supply, {}, 42, 56, 0x6ffbad);
    for (auto& m : mobs) {
        if (!m.live() || m.kind == ender)
            continue;
        if (m.boss())
            hurtMob(m, m.total * .15f);
        else if (inStrike(m.p, m.rad()))
            m.hp = 0; // Keep ordinary scoring, drops and kill credit, including the outer rim.
    }
    std::erase_if(darts, [this](const Dart& d) { return inStrike(d.p, d.radius); });
    for (int wing = -1; wing <= 1; ++wing)
        for (int side : {-1, 1})
            effect(Effect::Blast, pos + framing + Vec{side * 319.f, wing * 213.f}, {}, 33, 169, 0xffc444);
    effect(Effect::NovaRing, pos + framing, {}, 38, 745, friendlyBlue);
    shock = max(shock, 11);
    sfx(Sound::Impact);
}

// Only chain through live, damageable targets. Remember the whole path so
// two durable neighbours cannot monopolise a chain in a dense swarm.
static Enemy* nextLink(Game& g, Vec from, float range, std::span<const int> hit = {}) {
    Enemy* best = nullptr;
    float distance = sqr(range);
    for (auto& m : g.mobs) {
        const float r = (m.p - from).sq();
        if (!m.live() || m.kind == ender || r >= distance ||
            !inDamageArea(g, m) ||
            std::find(hit.begin(), hit.end(), m.id) != hit.end())
            continue;
        distance = r;
        best = &m;
    }
    return best;
}

void Game::fireWeapons() {
    supportRun();
    // The right stick favours an enemy in a forward cone. If the cone is
    // empty, keep the normal firing rules, including area-weapon clustering.
    auto priority = [&]() {
        Enemy* best = nullptr;
        if (focus.sq() > 0) {
            float score = -1;
            nearby(pos, 301, [&](Enemy& m) {
                Vec offset = m.p - pos;
                if (m.kind == ender || offset.sq() >= sqr(301))
                    return;
                float alignment = focus.dot(offset.unit());
                float weight = alignment - offset.len() * .0004f;
                if (alignment > .74f && weight > score) {
                    score = weight;
                    best = &m;
                }
            });
        }
        return best;
    };
    auto* preferred = priority();
    auto* near = preferred ? preferred : nearest(pos, 301);
    if (near)
        aim = (near->p - pos).unit();
    for (int k = 0; k < slotCount; ++k) {
        int w = slots[k];
        auto& m = mounts[w];
        // The special-attack clocks advance even if the close-range trigger
        // is idle or a previous slot already finished the last close target.
        if (m.rank >= 7 && --m.mineCD <= 0) {
            const int mines = 1 + (m.rank - 7) / 4;
            const float angle = steering.angle() + pi + .55f * k;
            for (int j = 0; j < mines; ++j) {
                Vec p = pos + polar(angle + j * 2.4f, 76 + 26 * (j % 4));
                danger(Hazard::Mine, p, {}, 14, 252, 90, 67, blueprints[w].color);
            }
            m.mineCD = 139 + 7 * w;
        }
        if (m.rank >= 6) {
            if (m.aux > 0)
                --m.aux;
            if (!m.aux)
                if (auto* t = nextLink(*this, pos, 518))
                    overdrive(w, m, t->p);
        }
        if (near && --m.cooldown <= 0) {
            if (preferred && !preferred->live())
                preferred = priority();
            Enemy* target = preferred ? preferred : near->live() ? near : nearest(pos, 308);
            if (!target) {
                m.cooldown = 0;
                continue;
            }
            if (!preferred && (w == Nova || w == Vortex || w == Flare)) {
                int idx = clusterTarget(342);
                if (idx >= 0)
                    target = &mobs[idx];
            }
            discharge(w, m, *target);
            if (!recoil)
                recoil = 8;
            ++m.bursts;
        }
    }
    if (!near)
        return;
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
void Game::overdrive(int w, Mount& mount, Vec focal) {
    int mods = mount.rank - 6;
    u32 col = blueprints[w].color;
    mount.aux = 139 + 7 * w;
    float shift = tick * .081f;
    if (mods >= 2) {
        const int linksWanted = min(maxMobs, 3 + (mods - 2) / 4);
        array<int, maxMobs> hit;
        Vec from = pos;
        for (int j = 0; j < linksWanted; ++j) {
            auto* t = nextLink(*this, from, j ? 287 : 518, std::span(hit).first(j));
            if (!t)
                break;
            hit[j] = t->id;
            effect(Effect::Arc, from, t->p, 26, 6, 0x62eaff);
            from = t->p;
            hurtMob(*t, 38);
        }
        sfx(Sound::Arc);
    }
    switch (w) {
        case Salvo:
            for (int j = 0; j < 5; ++j) {
                Vec launch = pos + polar(tau * j / 5 + shift, 113);
                spawnShot(Shot::Missile, launch, (launch - pos).perp() * 3, 126, 29, 8, col, 1);
                effect(Effect::Ring, launch, {}, 16, 24, friendlyBlue);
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
                beam(a, b, 4, 44);
                effect(Effect::Arc, a, b, 17, 4, col);
            }
            sfx(Sound::Arc);
            break;
        case Lance:
            for (int j = 0; j < 4; ++j) {
                Vec start = focal + polar(shift + j * pi * .5f, 284);
                beam(start, focal + (focal - start) * .54f, 5, 17);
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
                beam(start, focal, 6, 32, true);
                effect(Effect::Ring, start, {}, 18, 42, friendlyBlue);
            }
            sfx(Sound::Ping);
            break;
        case Vortex:
            for (int j = 0; j < 14; ++j) {
                Vec out = polar(j * tau / 14 + shift);
                spawnShot(Shot::Petal, focal + out * 197, out * -366, 36, 11, 8, col, 1, -1, 2);
            }
            effect(Effect::Pulse, focal, {}, 51, 197, friendlyBlue);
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
    if (mods >= 3)
        for (int j = 0; j < 2 + (mods - 3) / 4; ++j)
            spawnShot(Shot::Missile, pos, aim.perp().rot(j * pi + .35f * j) * 212, 122, 48 + mods * 3, 9, col,
                      2);
    if (mods >= 4) {
        int petals = 6 + 2 * ((mods - 4) / 4);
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
                array<int, 6> hit{};
                Vec at = l ? enemy->p - Vec{66, 470} : pos;
                for (int j = 0; enemy && j < 4 + r / 2; ++j) {
                    effect(Effect::Arc, at, enemy->p, 16, 6, c);
                    at = enemy->p;
                    hit[j] = enemy->id;
                    hurtMob(*enemy, 29 * amp);
                    if (r >= 4 && !enemy->boss()) {
                        enemy->stun = 15;
                        enemy->slow = 85;
                        enemy->v = {};
                    }
                    enemy = nextLink(*this, at, 222, std::span(hit).first(j + 1));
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
                beam(pos, pos + d * 787, 8, 45 * amp, r >= 4);
                if (r >= 3)
                    for (int k : {-1, 1})
                        beam(pos, pos + d.rot(.18f * k) * 678, 4, 25 * amp, r >= 4);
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
                    beam(first, orig, 7, 32 * amp);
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
                    beam(p, o, 19, 90 * amp, true);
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
            // Only the main sun gets Daybreak. Secondary suns retain the rotating rays.
            danger(Hazard::Flare, p, {}, 17, 87, 114, 35 * amp, c, r);
            if (r >= 3)
                danger(Hazard::Flare, pos - dir * 182, {}, 24, 74, 103, 29 * amp, c, 2);
            if (r >= 5)
                danger(Hazard::Flare, pos - steering * 75, {}, 32, 84, 98, 33 * amp, c, 2);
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
                        danger(Hazard::Ember, a.p, {}, 1, 79, 42, a.damage * .22f, a.color, 5);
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
