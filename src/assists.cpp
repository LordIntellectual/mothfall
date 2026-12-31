// SPDX-License-Identifier: MPL-2.0
#include "sim.hpp"
#include <span>

namespace mf {
namespace {
using Phase = RescuePhase;
constexpr u32 yellow = 0xffdb33;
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
        g.effect(Effect::Ping, d.p, {}, 12, 11, friendlyBlue);
        return true;
    });
}
void blast(Game& g, Vec p, float radius, float damage, bool slam = false) {
    sweep(g, p, p, radius, damage, slam);
    g.effect(Effect::Blast, p, {}, 23, radius, friendlyBlue);
    g.effect(Effect::Ring, p, {}, 25, radius, friendlyBlue);
}
// Score complete attacks once, before displaying the landing circle or lane.
// A short lead helps when the pilot runs. Moving after the tell cannot steer it.
enum class Move { Slam, Haymaker, Dash };
Vec destination(Game& g, Vec start, Move move) {
    bool leap = move == Move::Slam, duelling = move == Move::Dash;
    float reach = leap ? slamRadius : duelling ? rexLane : punchRadius;
    Vec lead = g.vel.limit(170) * .38f;
    float rotation = g.assist.rng.range(0, tau);
    float best = -1e9f;
    Vec goal{};
    for (int i = 0; i < 32; ++i) {
        Vec offset = polar(rotation + i * tau / 32, i % 2 ? 232.f : 158.f) + lead;
        Vec end = g.pos + offset.unit() * clamp(offset.len(), 112.f, 270.f);
        float length = (end - start).len();
        if (length < (leap ? 100.f : 205.f))
            continue;
        float score = -std::abs(length - (leap ? 245 : 380)) * .009f;
        score -= (end - g.pos - lead).len() * .003f;
        Vec other = leap ? g.assist.boxer : g.assist.landing;
        if (!duelling && (end - other).sq() < sqr(105))
            score -= 3;
        for (const auto& m : g.mobs) {
            if (!m.live() || m.kind == ender || (m.p - g.pos).sq() > sqr(520))
                continue;
            Vec predicted = m.p + m.v.limit(160) * (leap ? .63f : duelling ? .10f : .78f);
            float distance = leap ? (end - predicted).sq() : segdist2(predicted, start, end);
            float radius = reach + m.rad();
            if (distance < sqr(radius))
                score += (m.boss() ? 10.f : 1.f) * (1.25f - .6f * distance / sqr(radius));
        }
        if (score > best) {
            best = score;
            goal = end;
        }
    }
    return goal;
}
void scatter(Game& g, BananaBurst& f) {
    if (++f.age < bounceTicks + scatterTicks)
        return;
    for (int i = 0; i < bananaCount; ++i)
        blast(g, f.banana(i), bananaRadius, 78);
    g.sfx(Sound::Impact);
    f.age = -1;
}
void blossom(Game& g) {
    auto& f = g.assist.fruit;
    if (--f.cooldown <= 0) {
        Vec goal = g.pos + g.assist.rng.dir() * 184;
        float best = 1e9f;
        for (const auto& m : g.mobs) {
            float distance = (m.p - g.pos).sq();
            if (m.live() && m.kind != ender && g.inStrike(m.p, 0) && distance < best) {
                best = distance;
                goal = m.p + m.v.limit(155) * .46f;
            }
        }
        f = {0, 4 * hz, g.pos, g.pos + (goal - g.pos).limit(255), g.assist.rng.range(0, tau)};
        g.sfx(Sound::Tap);
    } else if (f.age >= bounceTicks) {
        scatter(g, f);
    } else if (f.age >= 0) {
        if (++f.age == bounceTicks) {
            blast(g, f.end, bunchRadius, 220);
            g.sfx(Sound::Burst);
        } else if (f.age % (bounceTicks / 3) == 0) {
            g.effect(Effect::Ring, f.bunch(), {}, 14, 27, friendlyBlue);
            g.sfx(Sound::Tap);
        }
    }
}
void volley(PowdurState& p, Vec position, float angle, ShardOrigin origin) {
    const int count = origin == ShardOrigin::Award ? 16 : 8;
    const int life = origin == ShardOrigin::Award ? 78 : 42;
    for (int i = 0; i < count; ++i)
        p.shards.push_back({position, polar(angle + tau * i / count, 520), life, origin});
}
void shatter(Game& g, Enemy& m) {
    m.assisted = true;
    g.assist.powdur.bursts.push_back(m.p);
    g.effect(Effect::Blast, m.p, {}, 14, 36, 0xdaa2ff);
    g.effect(Effect::Ring, m.p, {}, 16, 40, friendlyBlue);
}
void crystals(Game& g) {
    auto& a = g.assist;
    auto& p = a.powdur;
    for (auto& s : p.shards) {
        Vec from = s.p;
        s.p += s.velocity * step;
        Enemy* target = nullptr;
        // Sweep the segment so a shard can never skip a small target.
        g.nearby(s.p, 90, [&](Enemy& m) {
            if (m.kind == ender || segdist2(m.p, from, s.p) > sqr(m.rad() + 5))
                return;
            if (!target || (m.p - from).sq() < (target->p - from).sq())
                target = &m;
        });
        if (target) {
            g.hurtMob(*target, target->boss() ? 24 : 96);
            if (!target->live()) {
                if (s.origin == ShardOrigin::Award)
                    shatter(g, *target);
                else
                    target->assisted = true; // Suppress burner death fire without another burst.
            }
            s.life = 0;
        } else
            --s.life;
    }
    std::erase_if(p.shards, [](const Shard& s) { return s.life <= 0; });
    if ((a.gifts & assistRoster[1].bit) && --p.cooldown <= 0) {
        p.cooldown = awardInterval;
        volley(p, g.pos, a.rng.range(0, tau), ShardOrigin::Award);
        g.sfx(Sound::Beam);
    }
}
void skip(Game& g) {
    auto& a = g.assist;
    auto& p = a.powdur;
    // Commit to a route for two strides. Steer through crowds, never snap to the pilot.
    if (a.age % (2 * skipTicks) == 0) {
        float best = -1e9f;
        float phase = a.rng.range(0, tau);
        for (int i = 0; i < 16; ++i) {
            Vec end = g.pos + g.vel.limit(180) * .4f + polar(phase + i * tau / 16, i % 2 ? 228 : 162);
            float score = -std::abs((end - p.feet).len() - 260.f) * .025f;
            for (auto& m : g.mobs) {
                if (m.live() && m.kind != ender && segdist2(m.p, p.feet, end) < sqr(auraRadius + m.rad()))
                    score += m.boss() ? 10 : 1;
            }
            if (score > best) {
                p.goal = end;
                best = score;
            }
        }
    }
    float stride = a.age * (2 * tau / skipTicks);
    float speed = clamp((p.goal - p.feet).len() * 2.f, 150.f, 335.f);
    Vec direction = (p.goal - p.feet).unit();
    p.velocity = mix(p.velocity, direction * speed, .12f);
    if (std::abs(p.velocity.x) > 30)
        p.face = p.velocity.x < 0 ? -1 : 1;
    p.feet += p.velocity * (step * (1 - .27f * std::cos(stride)));
    for (auto& m : g.mobs) {
        if (!m.live() || m.kind == ender || (m.p - p.feet).sq() > sqr(auraRadius + m.rad()))
            continue;
        if (m.boss()) {
            if (a.age % auraInterval == 0)
                g.hurtMob(m, m.total * .0035f);
        } else {
            m.hp = 0;
            shatter(g, m);
        }
    }
}
// Strays keep independent destinations relative to their leader. The pack and
// the Rose use separate storage so extraction never removes a run reward.
void callStrays(std::span<Stray> cats, Vec origin, float reach, Rng& rng) {
    float start = rng.range(0, tau);
    for (size_t i = 0; i < cats.size(); ++i) {
        auto& cat = cats[i];
        cat = {};
        Vec out = polar(start + tau * i / cats.size());
        cat.feet = origin;
        cat.offset = out * rng.range(reach * .62f, reach);
        cat.velocity = out * rng.range(300, 425);
        cat.face = out.x < 0 ? -1 : 1;
        cat.retarget = 21 + rng.n(22);
        cat.stride = rng.range(0, 4);
    }
}
void roam(Game& g, std::span<Stray> cats, Vec leader, float reach) {
    auto& rng = g.assist.rng;
    for (auto& cat : cats) {
        Vec gap = cat.feet - leader;
        if (--cat.retarget <= 0 || (cat.offset - gap).sq() < sqr(21)) {
            cat.retarget = 30 + rng.n(24);
            // Pick a new stretch of the deck. Pounce on a moth near it if possible.
            float angle = gap.angle() + (rng.n(2) ? 1.f : -1.f) * rng.range(.8f, 2.5f);
            cat.offset = polar(angle, rng.range(.42f, 1.f) * reach);
            Vec goal = leader + cat.offset;
            float closest = sqr(92);
            g.nearby(goal, 92, [&](Enemy& m) {
                float d = (m.p - goal).sq();
                if (m.kind != ender && d < closest && (m.p - leader).sq() < sqr(reach)) {
                    closest = d;
                    cat.offset = m.p - leader + m.v.limit(150) * .25f;
                }
            });
        }
        Vec push{};
        for (const auto& other : cats) {
            Vec away = cat.feet - other.feet;
            if (away.sq() > .01f && away.sq() < sqr(40))
                push += away.unit() * (40 - away.len());
        }
        Vec wish = cat.offset - gap;
        float speed = clamp(wish.len() * 2.5f, 216.f, 450.f);
        cat.velocity = mix(cat.velocity, (wish.unit() * speed + push.limit(48) * 6).limit(490), .14f);
        Vec from = cat.feet;
        cat.feet += cat.velocity * step;
        cat.stride = wrap(cat.stride + cat.velocity.len() * step / 17, 4.f);
        if (std::abs(cat.velocity.x) > 42)
            cat.face = cat.velocity.x < 0 ? -1 : 1;
        if (cat.rest > 0)
            --cat.rest;
        g.nearby(cat.feet, 95, [&](Enemy& m) {
            if (m.kind == ender || segdist2(m.p, from, cat.feet) > sqr(strayRadius + m.rad()))
                return;
            if (m.boss()) {
                if (cat.rest)
                    return;
                cat.rest = 24;
                g.hurtMob(m, 30);
            } else {
                m.hp = 0;
                m.assisted = true;
            }
            g.effect(Effect::Ping, m.p, {}, 10, 14, friendlyBlue);
        });
        for (auto& d : g.darts) {
            if (d.ttl <= 0)
                continue;
            // Sweep the relative motion before the shot can hit Nightfire this tick.
            Vec end = d.p + (d.curl ? d.v.rot(d.curl * step) : d.v) * step;
            if (segdist2({}, d.p - from, end - cat.feet) <= sqr(strayRadius + d.radius)) {
                d.ttl = 0;
                g.effect(Effect::Ping, d.p, {}, 10, 11, friendlyBlue);
            }
        }
    }
    std::erase_if(g.darts, [](const Dart& d) { return d.ttl <= 0; });
}
void leadStrays(Game& g) {
    auto& e = g.assist.ember;
    // Follow beside Nightfire, leaving the pilot and her aiming reticle clear.
    Vec flank = polar(g.assist.age * .014f + 2.5f, 103);
    Vec wish = g.pos + flank + g.vel.limit(220) * .18f - e.feet;
    e.velocity = mix(e.velocity, (wish * 5).limit(370), .12f);
    e.feet += e.velocity * step;
    e.stride = wrap(e.stride + e.velocity.len() * step / 23, 4.f);
    if (std::abs(e.velocity.x) > 27)
        e.face = e.velocity.x < 0 ? -1 : 1;
    roam(g, e.pack, e.feet, packRange);
}

// Pick one heading for the whole fan. Give close swarms and bosses priority.
float fanHeading(Game& g, Vec from) {
    static const auto headings = [] {
        array<Vec, 32> directions;
        for (int i = 0; i < int(directions.size()); ++i)
            directions[i] = polar(i * tau / directions.size());
        return directions;
    }();
    array<float, headings.size()> scores{};
    for (const auto& m : g.mobs) {
        if (!m.live() || m.kind == ender)
            continue;
        Vec v = m.p - from;
        float distance = v.len();
        if (distance > 670)
            continue;
        v = (v + m.v.limit(170) * (distance / roundSpeed)).unit();
        float weight = (m.boss() ? 7.f : 1.f) / (1 + distance * .003f);
        for (int i = 0; i < int(scores.size()); ++i) {
            float dot = headings[i].dot(v);
            if (dot >= .7071f)
                scores[i] += weight * dot;
        }
    }
    auto best = std::max_element(scores.begin(), scores.end());
    return *best > 0 ? (best - scores.begin()) * tau / scores.size() : g.aim.angle();
}
void pistolFan(Game& g, Vec origin, float angle, int elapsed) {
    if (elapsed < 0 || elapsed >= rexWaves * rexInterval || elapsed % rexInterval)
        return;
    // Interleave the five outer spokes and four gaps for a 90-degree fan.
    for (int i = (elapsed / rexInterval) % 2; i <= 8; i += 2)
        g.assist.rex.rounds.push_back({origin, polar(angle + (i - 4) * pi / 16, roundSpeed)});
    g.effect(Effect::Ping, origin, {}, 6, 16, friendlyBlue);
    g.sfx(Sound::Pistol);
}
void fireSignet(Game& g) {
    auto& r = g.assist.rex;
    if (g.assist.gifts & assistRoster[2].bit) {
        Vec origin = g.pos - Vec{0, 28};
        if (--r.cooldown <= 0) {
            r.cooldown = signetInterval;
            r.signetAim = fanHeading(g, origin);
            g.effect(Effect::Ring, origin, {}, 18, 42, friendlyBlue);
        }
        pistolFan(g, origin, r.signetAim, signetInterval - r.cooldown);
    }
}
void silverRounds(Game& g) {
    auto& r = g.assist.rex;
    if (r.rounds.empty())
        return;
    for (auto& b : r.rounds) {
        Vec dir = b.velocity / roundSpeed;
        constexpr float travel = roundSpeed * step;
        // Keep the first two circle entries in travel order, independent of grid order.
        struct Hit {
            Enemy* target = nullptr;
            float at = travel + 1;
        };
        Hit first, second;
        g.nearby(b.p, travel + roundRadius + 70, [&](Enemy& m) {
            if (m.id == b.firstHit || m.kind == ender)
                return;
            Vec delta = m.p - b.p;
            float chord = sqr(m.rad() + roundRadius) - sqr(delta.dot(dir.perp()));
            if (chord < 0)
                return;
            float along = delta.dot(dir), half = std::sqrt(chord);
            if (along + half < 0 || along - half > travel)
                return;
            Hit hit{&m, max(0.f, along - half)};
            if (hit.at < first.at) {
                second = first;
                first = hit;
            } else if (hit.at < second.at)
                second = hit;
        });
        float reach = travel;
        for (auto hit : {first, second}) {
            if (!hit.target)
                break;
            auto& m = *hit.target;
            g.hurtMob(m, m.boss() ? 32 : 180);
            if (!m.live())
                m.assisted = true;
            if (b.firstHit >= 0) {
                reach = hit.at;
                b.life = 0;
                break;
            }
            b.firstHit = m.id;
        }
        // Sweep both moving shots only up to the second body. Interceptions cost no pierce.
        Vec end = b.p + dir * reach;
        for (auto& d : g.darts) {
            if (d.ttl <= 0)
                continue;
            Vec offset = d.p - b.p;
            float radius = roundRadius + d.radius;
            // A cheap broad phase keeps dense boss patterns affordable.
            float limit = radius + travel + (std::abs(d.v.x) + std::abs(d.v.y)) * step;
            if (offset.sq() > sqr(limit))
                continue;
            Vec velocity = d.curl ? d.v.rot(d.curl * step) : d.v;
            if (segdist2({}, offset, d.p + velocity * (reach / roundSpeed) - end) <= sqr(radius)) {
                d.ttl = 0;
                g.effect(Effect::Ping, d.p, {}, 10, 12, friendlyBlue);
            }
        }
        b.p = end;
        --b.life;
    }
    std::erase_if(r.rounds, [](const SilverRound& b) { return b.life <= 0; });
    std::erase_if(g.darts, [](const Dart& d) { return d.ttl <= 0; });
}
void lunge(Game& g, Vec from, Vec to, float radius, int strike, float damage) {
    sweep(g, from, to, radius, 0);
    for (auto& m : g.mobs) {
        if (m.live() && m.boss() && m.kind != ender && m.lastSweep != strike &&
            segdist2(m.p, from, to) <= sqr(radius + m.rad())) {
            m.lastSweep = strike;
            g.hurtMob(m, damage);
        }
    }
}
void duel(Game& g) {
    auto& r = g.assist.rex;
    int frame = g.assist.age % rexCycle;
    if (frame == 0) {
        r.aim = fanHeading(g, r.feet - Vec{0, 45});
        // Keep the same shoulder for a vertical shot, even with round-off at pi/2.
        float dx = std::cos(r.aim);
        if (std::abs(dx) > .001f)
            r.face = dx < 0 ? -1 : 1;
    }
    if (frame < rexDashStart) {
        pistolFan(g, r.muzzle(), r.aim, frame - rexDraw);
        return;
    }
    if (frame == rexDashStart) {
        r.start = r.feet;
        r.end = destination(g, r.start, Move::Dash);
        r.face = r.end.x < r.start.x ? -1 : 1;
        g.sfx(Sound::Dash);
        g.effect(Effect::Beam, r.start, r.end, 15, 8, friendlyBlue);
    }
    Vec last = r.feet;
    float u = (frame - rexDashStart + 1.f) / (rexCycle - rexDashStart);
    r.feet = mix(r.start, r.end, 1 - sqr(1 - u));
    lunge(g, last, r.feet, rexLane, g.tick - frame, 320);
}

void duo(Game& g) {
    auto& a = g.assist;
    int j = a.jump(), p = a.punch();
    if (j == 0) {
        a.launch = a.juju;
        a.landing = destination(g, a.launch, Move::Slam);
        g.sfx(Sound::JujuJump);
    }
    if (j <= jumpTicks) {
        a.juju = mix(a.launch, a.landing, smooth(float(j) / jumpTicks));
        if (j == jumpTicks) {
            blast(g, a.landing, slamRadius, 0, true);
            g.shock = max(g.shock, 8);
            a.slamFruit = {bounceTicks, 0, a.landing, a.landing, a.rng.range(0, tau), 210};
            g.sfx(Sound::JujuSlam);
        }
    }
    if (p == 0) {
        a.rear = a.boxer;
        a.fist = destination(g, a.rear, Move::Haymaker);
    }
    if (p >= chargeTicks && p < chargeTicks + slideTicks) {
        Vec last = a.boxer;
        float u = (p - chargeTicks + 1.f) / slideTicks;
        a.boxer = mix(a.rear, a.fist, 1 - sqr(1 - u));
        if (p == chargeTicks) {
            g.sfx(Sound::Flyby);
            g.effect(Effect::Beam, a.rear, a.fist, 18, 16, friendlyBlue);
        }
        lunge(g, last, a.boxer, punchRadius, g.tick - p, 450);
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
    if (assist.spec().id == Partner::Rexworth) {
        assist.rex.feet = assist.captive;
    } else if (assist.spec().id == Partner::Ember) {
        auto& e = assist.ember;
        e.feet = assist.captive;
        e.velocity = {};
        e.stride = 0;
        callStrays(e.pack, e.feet, packRange, assist.rng);
    } else if (assist.spec().id == Partner::Powdur) {
        assist.powdur.feet = assist.captive;
        assist.powdur.velocity = {};
    } else {
        assist.juju = assist.captive + Vec{-34, 0};
        assist.boxer = assist.captive + Vec{34, 0};
    }
    assist.remaining = assist.spec().duration;
    effect(Effect::Warp, assist.captive, {}, 26, 100, assist.spec().color);
}
void Game::assistCombat() {
    auto& a = assist;
    crystals(*this);
    fireSignet(*this);
    if (a.gifts & assistRoster[3].bit)
        roam(*this, a.ember.guards, pos, roseRange);
    if (a.slamFruit.age >= bounceTicks)
        scatter(*this, a.slamFruit);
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
            case Partner::Powdur:
                skip(*this);
                break;
            case Partner::Rexworth:
                duel(*this);
                break;
            case Partner::Ember:
                leadStrays(*this);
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
        if (a.spec().id == Partner::Ember) {
            a.ember.pack = {};
            if (first)
                callStrays(a.ember.guards, pos, roseRange, a.rng);
        }
        toast(string(a.spec().gift) + (first ? "  /  Acquired" : "  /  Already equipped"), a.spec().color);
        sfx(Sound::Reward);
    }
    silverRounds(*this);
    // Append bursts after collision checks so the active shard list stays stable.
    auto& p = a.powdur;
    if (!p.bursts.empty()) {
        for (Vec origin : p.bursts)
            volley(p, origin, a.rng.range(0, tau), ShardOrigin::Burst);
        p.bursts.clear();
        sfx(Sound::Arc);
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
            sfx(Sound::AssistBanner);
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
