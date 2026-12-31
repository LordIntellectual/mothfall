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
void checkAttackMarkers() {
    Game g(51);
    g.begin();
    g.mobs.clear();
    g.fx.clear();
    g.detonate({}, 72, 1, 0xff4400);
    g.beam({}, {80, 0}, 12, 1);
    verify(g.fx.size() == 3 && g.fx[1].type == Effect::Ring && g.fx[1].color == friendlyBlue &&
          g.fx[2].type == Effect::Beam && g.fx[2].color == friendlyBlue, "friendly damage cues");
    g.fx.clear();
    g.danger(Hazard::Rift, {100, 0}, {200, 0}, 0, 12, 15, 1, friendlyBlue);
    g.moveHazards();
    verify(!g.fx.empty() && g.fx.front().color == hostileRed, "hostile cue overrides source colour");
}
void checkDuoMovement() {
    Game g(655);
    g.begin();
    g.mobs.clear();
    auto& a = g.assist;
    a.change(RescuePhase::Captive);
    a.captive = g.pos;
    auto heard = [&](Sound s) { return std::count(g.cues.begin(), g.cues.end(), s) == 1; };
    g.assistEncounter();
    verify(heard(Sound::AssistBanner) && !heard(Sound::Rescue), "distinct banner cue");
    for (int take : {0, 1}) {
        auto wave = synth(Sound::AssistBanner, take);
        auto hit = std::max_element(wave.begin(), wave.end(), [](int x, int y) { return std::abs(x) < std::abs(y); });
        verify(hit - wave.begin() < 2 * soundRate / hz && std::abs(int(*hit)) > 8000,
               "rescue impact missed the first frame");
    }
    for (int i = 0; i < cutInTicks; ++i)
        g.stepFrame();
    auto tick = [&] {
        g.cues.clear();
        ++g.tick;
        g.assistCombat();
    };
    Vec pivot = a.boxer;
    tick();
    auto nearby = [&](Vec point) {
        float d = (point - g.pos).len();
        return d > 110 && d < 271;
    };
    verify(heard(Sound::JujuJump) && nearby(a.landing) && nearby(a.fist), "offset opening targets");
    Vec circle = a.landing, lane = a.fist;
    while (a.age <= jumpTicks) {
        g.pos += Vec{3, 0};
        tick();
    }
    verify(heard(Sound::JujuSlam) && a.slamFruit.age == bounceTicks, "landing cue and burst");
    verify((circle - a.juju).len() < .01f && (pivot - a.boxer).sq() == 0 &&
           (lane - a.fist).sq() == 0, "movement cannot steer a committed attack");
    while (a.age < chargeTicks + slideTicks)
        tick();
    Vec rest = a.boxer;
    g.pos += Vec{670, 0};
    while (a.slamFruit.age < bounceTicks + scatterTicks - 1)
        tick();
    for (int i = 0; i < bananaCount; ++i) {
        Vec tip = a.slamFruit.banana(i, 1);
        g.spawn(0, tip);
        g.darts.push_back({tip, {}, 99, 4, 0, 0, 10});
    }
    // A previous rescue's Blossom may detonate on the same tick.
    a.gifts = a.spec().bit;
    a.fruit = {bounceTicks - 1, 100, g.pos, g.pos, 0};
    g.spawn(0, g.pos);
    tick();
    verify(a.slamFruit.age == -1 && a.fruit.age == bounceTicks && g.darts.empty() &&
           std::none_of(g.mobs.begin(), g.mobs.end(), [](const auto& m) { return m.live(); }),
           "slam bananas and gift must resolve separately");
    while (a.age < leapPeriod)
        tick();
    verify((a.juju - circle).len() < .01f && (a.boxer - rest).sq() == 0 &&
           (rest - lane).len() < .01f, "hold the landing points");
    tick();
    verify(heard(Sound::JujuJump) && nearby(a.landing), "next leap retargets");
    while (a.age <= punchPeriod)
        tick();
    verify((a.boxer - rest).sq() == 0 && nearby(a.fist), "next windup retargets in place");
}
void checkRescueSupplies() {
    Game g(71);
    g.begin();
    g.mobs.clear();
    g.hp = 50;
    for (int i = 1; i <= 5; ++i) {
        g.loot.push_back({Item::Friend, g.pos, {}, 1, 0, false});
        g.moveLoot();
        verify(g.hp == 50 + 5 * i && g.stats.saved == i && g.loot.empty(), "five HP per Heat Seeker");
        verify((g.flight == 0) == (i == 5), "one strike per five rescues");
    }
    for (int i = 0; i < 110; ++i) {
        g.supportRun();
        g.moveLoot();
    }
    verify(g.loot.size() == 1 && g.loot.front().type == Item::Med && g.hp == 75, "one regular med drop");
    g.pos = g.loot.front().p;
    g.moveLoot();
    verify(g.hp == 91 && g.loot.empty(), "normal pickup heal");
    g.hp = g.maxHp - 1;
    g.loot.push_back({Item::Friend, g.pos, {}, 1, 0, false});
    g.moveLoot();
    verify(g.hp == g.maxHp, "no overhealing");
}
void checkAuraBurst() {
    Game g(812);
    g.begin(Salvo);
    g.mobs.clear();
    auto& a = g.assist;
    a.index = 1;
    a.change(RescuePhase::Active);
    a.remaining = a.spec().duration;
    a.powdur.feet = g.pos;
    auto& shards = a.powdur.shards;
    auto advance = [&] {
        ++g.tick;
        g.indexMobs();
        g.assistCombat();
        g.processFallen();
    };
    g.spawn(0, g.pos);
    advance();
    verify(shards.size() == 8 && g.stats.kills == 1, "one aura kill releases eight shards");
    // Place a moth beyond the aura on the path of one outgoing shard.
    g.spawn(7, g.pos + shards.front().velocity.unit() * 284.f);
    for (int i = 0; i < 32; ++i)
        advance();
    verify(g.stats.kills == 2 && g.darts.empty() && shards.size() == 7,
           "an aura shard kills a burner without producing more shards or hostile shots");
}
void checkPowdur() {
    checkAuraBurst();
    Game g(39);
    g.profile.assists = 1;
    g.begin(Salvo);
    g.mobs.clear();
    auto& a = g.assist;
    auto& p = a.powdur;
    a.index = 1;
    a.change(RescuePhase::Captive);
    a.captive = g.pos;
    g.assistEncounter();
    verify(g.profile.assists == 3 && a.phase == RescuePhase::Banner, "both discoveries retained");
    for (int i = 0; i < cutInTicks; ++i)
        g.stepFrame();
    auto step = [&] {
        ++g.tick;
        g.indexMobs();
        g.assistCombat();
    };
    g.spawn(0, g.pos);
    // The first skip moves less than one unit. Straddle the aura with the moths' near edges.
    g.spawn(7, g.pos + Vec{auraRadius + species[7].radius - 1, 0});
    g.spawn(2, g.pos + Vec{auraRadius + species[2].radius + 1, 0});
    step();
    verify(!g.mobs[0].live() && !g.mobs[1].live() && g.mobs[2].live() && p.shards.size() == 16,
           "aura clears contacts and emits eight shards per defeat");
    g.processFallen();
    verify(g.stats.kills == 2 && g.darts.empty(), "aura kill credit and burner suppression");
    p.shards.clear();
    g.mobs.clear();
    g.spawn(swarmKinds, g.pos);
    g.spawn(ender, g.pos);
    for (int i = 0; i < auraInterval * 2; ++i)
        step();
    verify(std::abs(g.mobs[0].hp / g.mobs[0].total - .993f) < .0001f &&
           g.mobs[1].hp == g.mobs[1].total, "rapid aura ticks and Last Light immunity");
    g.mobs.clear();
    float travel = 0;
    for (int i = 0; i < 30 * hz - 1 - 2 * auraInterval; ++i) {
        Vec last = p.feet;
        step();
        float distance = (last - p.feet).len();
        verify(distance < 8, "Powdur crossed the arena discontinuously");
        travel += distance;
    }
    verify(a.phase == RescuePhase::Extract && travel > 3000 && !a.gifts, "skip for thirty seconds");
    a.gifts = 1;
    for (int i = 0; i < vineTicks; ++i)
        step();
    step();
    verify(a.gifts == 3 && p.shards.size() == 16 && a.fruit.age >= 0 && g.slotCount == 1,
           "both awards fire independently of weapon slots");
    for (int i = 0; i < 16; ++i) {
        auto& s = p.shards[i];
        verify(s.origin == ShardOrigin::Award && (s.p - g.pos).sq() == 0 &&
               (s.velocity - polar(p.shards[0].velocity.angle() + i * tau / 16, 520)).len() < .01f,
               "sixteen equally spaced trophy directions");
    }
    g.spawn(0, g.pos + p.shards[0].velocity.unit() * 94.f);
    for (int i = 0; i < 12; ++i)
        step();
    verify(!g.mobs[0].live() && p.shards.size() == 23 && p.shards.back().origin == ShardOrigin::Burst,
           "a direct award kill releases eight shards");
    g.spawn(0, p.shards.back().p + p.shards.back().velocity.unit() * 30.f);
    step();
    step();
    verify(!g.mobs.back().live() && p.shards.size() == 22, "award burst kills without splitting again");
    g.mobs.clear();
    for (int i = 14; i < awardInterval - 1; ++i)
        step();
    verify(p.shards.empty(), "no early volley");
    step();
    verify(p.shards.size() == 16 && g.hp == g.maxHp, "repeat at four seconds, no friendly damage");
    g.page = Page::Results;
    g.begin();
    verify(g.profile.assists == 3 && !a.gifts && p.shards.empty(), "no award carryover");
}
void checkEmber() {
    Game g(43);
    g.profile.assists = 11;
    g.begin(Salvo);
    g.mobs.clear();
    auto& a = g.assist;
    auto& e = a.ember;
    a.index = 3;
    a.captive = g.pos;
    a.change(RescuePhase::Captive);
    g.assistEncounter();
    verify(g.profile.assists == 15 && a.phase == RescuePhase::Banner, "Ember discovery preserves previous rescues");
    int before = g.tick;
    for (int i = 0; i < cutInTicks; ++i)
        g.stepFrame();
    verify(g.tick == before && a.phase == RescuePhase::Active && a.remaining == 30 * hz, "Ember introduction");
    verify(e.pack.size() == 32 && e.guards.size() == 4, "Stray counts");
    for (const auto& cat : e.pack)
        verify((cat.feet - a.captive).sq() == 0 && cat.velocity.len() > 0, "Strays start at Ember");
    auto step = [&] {
        ++g.tick;
        g.indexMobs();
        g.assistCombat();
    };
    g.spawn(7, g.pos);
    g.spawn(0, g.pos + Vec{550, 0});
    g.darts.push_back({g.pos + Vec{-40, 0}, {4800, 0}, 90, 4, 0, 0, 10});
    g.darts.push_back({g.pos + Vec{550, 0}, {}, 90, 4, 0, 0, 10});
    step();
    verify(!g.mobs[0].live() && g.mobs[1].live() && g.darts.size() == 1 &&
           g.darts.front().v.sq() == 0, "Stray intercepts a crossing shot and only clears contacts");
    g.processFallen();
    verify(g.stats.kills == 1 && g.darts.size() == 1, "Stray scores and suppresses death shots");
    g.mobs.clear();
    g.darts.clear();
    g.spawn(swarmKinds, g.pos);
    g.spawn(ender, g.pos);
    step();
    float hp = g.mobs[0].hp;
    step();
    verify(hp < g.mobs[0].total && hp == g.mobs[0].hp && g.mobs[1].hp == g.mobs[1].total,
           "Strays respect boss cooldown and Last Light immunity");
    g.mobs.clear();
    for (int i = 0; i < 300; ++i) {
        g.pos.x += 3;
        step();
    }
    int spread = 0;
    for (const auto& cat : e.pack) {
        float dist = (cat.feet - e.feet).len();
        verify(dist < packRange * 2, "Stray keeps up with Ember");
        spread += dist > 100;
    }
    verify((e.feet - g.pos).len() < 200 && spread >= 12, "Ember follows and the pack spreads out");
    while (a.phase == RescuePhase::Active && a.age < 30 * hz)
        step();
    verify(a.phase == RescuePhase::Extract && !a.gifts, "pack departs before Rose is granted");
    for (int i = 0; i < vineTicks; ++i)
        step();
    verify(a.phase == RescuePhase::Idle && a.gifts == 4, "Ember's Rose");
    for (const auto& cat : e.guards)
        verify((cat.feet - g.pos).sq() == 0 && cat.velocity.len() > 0, "Rose calls four Strays from Nightfire");
    for (int i = 0; i < 35 * hz; ++i) {
        g.pos.y -= 2;
        step();
    }
    for (const auto& cat : e.guards)
        verify((cat.feet - g.pos).len() < roseRange * 2, "Rose follows without a timeout");
    a.index = 1;
    a.captive = g.pos;
    a.change(RescuePhase::Captive);
    g.spawn(0, e.guards[0].feet);
    g.darts.push_back({e.guards[3].feet, {}, 90, 4, 0, 0, 10});
    step();
    verify(!g.mobs[0].live() && g.darts.empty(), "Rose defends during another rescue");
    g.page = Page::Results;
    g.begin();
    verify(!a.gifts && g.profile.assists == 15, "only Ember discovery carries over");
}
void checkRexworthAim() {
    Game g(114);
    g.begin(Salvo);
    auto& a = g.assist;
    a.index = 2;
    for (int i = 0; i < 32; ++i) {
        g.mobs.clear();
        Vec heading = polar(i * tau / 32);
        a.captive = g.pos + Vec{27, 36};
        a.change(RescuePhase::Banner);
        a.age = cutInTicks - 1;
        g.assistBannerTick();
        auto& r = a.rex;
        Vec shoulderLine = a.captive - Vec{0, 45};
        g.spawn(0, shoulderLine + heading * 220);
        g.mobs.back().v = {};
        g.indexMobs();
        for (int j = 0; j <= rexDraw; ++j)
            g.assistCombat();
        verify(r.rounds.size() == 5 && (r.feet - a.captive).sq() == 0, "fire from a planted stance");
        verify((r.muzzle() - shoulderLine).dot(heading) > 20, "barrel points out towards the target");
        if (heading.y < -.999f)
            verify(std::abs(r.muzzle().x - r.feet.x) > 12, "overhead shot clears halo");
        for (const auto& shot : r.rounds)
            verify((shot.p - shot.velocity * step - r.muzzle()).sq() < .001f, "every shot leaves the visible muzzle");
        verify(r.rounds[2].velocity.unit().dot(heading) > .9999f, "centre shot follows target");
        r.rounds.clear();
    }
}
void checkRexworth() {
    checkRexworthAim();
    Game g(59);
    g.profile.assists = 7;
    g.begin(Salvo);
    g.mobs.clear();
    auto& a = g.assist;
    auto& r = a.rex;
    a.index = 2;
    a.captive = g.pos;
    a.change(RescuePhase::Captive);
    g.assistEncounter();
    verify(g.profile.assists == 15 && a.phase == RescuePhase::Banner, "Rexworth discovery keeps previous rescues");
    for (int i = 0; i < cutInTicks; ++i)
        g.stepFrame();
    verify(a.phase == RescuePhase::Active && a.remaining == 30 * hz, "Rexworth rescue");
    auto advance = [&] {
        ++g.tick;
        g.indexMobs();
        g.assistCombat();
    };
    // Collect each wave at birth, without waiting for the front shots to expire.
    auto checkFan = [&](Vec source) {
        int count = 0;
        float low = 10, high = -10;
        for (int i = 0; i <= (rexWaves - 1) * rexInterval; ++i) {
            advance();
            for (auto& shot : r.rounds) {
                ++count;
                verify((shot.p - shot.velocity * step - source).sq() < .001f, "round starts at its owner");
                low = min(low, shot.velocity.angle());
                high = max(high, shot.velocity.angle());
            }
            r.rounds.clear();
        }
        verify(count == 41 && std::abs(high - low - pi / 2) < .001f, "41 rounds spanning 90 degrees");
    };
    g.aim = {1, 0};
    for (int i = 0; i < rexDraw; ++i)
        advance();
    checkFan(r.muzzle());
    verify(a.age == rexDashStart && (r.feet - a.captive).sq() == 0, "planted during the volley");
    advance();
    verify((r.feet - a.captive).sq() > 0 && rexLane < punchRadius / 2, "immediate narrow dash");
    Vec centre = mix(r.start, r.end, .7f);
    Vec side = (r.end - r.start).unit().perp();
    g.spawn(0, centre);
    g.spawn(0, centre + side * (rexLane + 20));
    g.spawn(swarmKinds, centre);
    g.spawn(ender, centre);
    g.darts.push_back({centre, {}, 99, 4, 0, 0, 1});
    while (a.age < rexCycle)
        advance();
    verify(!g.mobs[0].live() && g.mobs[1].live() && g.darts.empty(), "dash lane and intercept");
    verify(g.mobs[2].total - g.mobs[2].hp == 320 && g.mobs[3].hp == g.mobs[3].total, "one dash hit per boss");
    g.mobs.clear();
    for (int i = 0; i <= rexDraw; ++i)
        advance();
    verify(r.rounds.size() == 5 && (r.feet - r.end).sq() < .001f, "firing resumes at the endpoint");
    while (a.phase == RescuePhase::Active)
        advance();
    verify(a.phase == RescuePhase::Extract && a.age == 0 && !a.gifts, "extract before reward");
    for (int i = 0; i < vineTicks; ++i)
        advance();
    verify(a.gifts == 8 && g.slotCount == 1, "signet costs no weapon slot");
    for (int i = 1; i < signetInterval; ++i)
        advance();
    verify(r.rounds.empty(), "signet waits six seconds");
    checkFan(g.pos - Vec{0, 28});
    while (r.cooldown > 1)
        advance();
    checkFan(g.pos - Vec{0, 28});
    // One round crosses a boss for multiple frames, intercepts a cloud of
    // enemy shots, hits its second body and stops in front of a third.
    g.spawn(swarmKinds, g.pos + Vec{40, 0});
    g.spawn(0, g.pos + Vec{140, 0});
    g.spawn(0, g.pos + Vec{190, 0});
    r.rounds.push_back({g.pos, {roundSpeed, 0}});
    for (int i = 0; i < 90; ++i)
        g.darts.push_back({g.pos + Vec{float(i), 0}, {}, 99, 3, 0, 0, 1});
    g.darts.push_back({g.pos + Vec{6, -22}, {0, 2640}, 99, 3, 0, 0, 1});
    g.darts.push_back({g.pos + Vec{180, 0}, {}, 99, 3, 0, 0, 1});
    for (int i = 0; i < 20; ++i)
        advance();
    verify(g.darts.size() == 1 && g.darts[0].p.x > g.pos.x + 170, "unlimited interceptions stop at second body");
    verify(g.mobs[0].total - g.mobs[0].hp == 32 && !g.mobs[1].live() && g.mobs[2].live() &&
           r.rounds.empty(), "pierce once and never hit the same boss twice");
    g.mobs.clear();
    for (float x : {26.f, 22.f, 18.f})
        g.spawn(0, g.pos + Vec{x, 0});
    r.rounds.push_back({g.pos, {roundSpeed, 0}});
    advance();
    verify(g.mobs[0].live() && !g.mobs[1].live() && !g.mobs[2].live() && r.rounds.empty(),
           "resolve overlapping contacts in travel order");
    verify(g.hp == g.maxHp, "friendly shots and dashes never hurt Nightfire");
    g.page = Page::Results;
    g.begin();
    verify(a.gifts == 0 && r.rounds.empty() && g.profile.assists == 15, "only the discovery survives");
}
void checkAssists() {
    checkRexworth();
    checkEmber();
    checkRescueSupplies();
    checkPowdur();
    checkDuoMovement();
    checkAttackMarkers();
    using Phase = RescuePhase;
    Game g(120, {}, false);
    int writes = 0;
    g.onSave = [&](const Profile& p) {
        verify(p.assists == 1 && p.runs == 0, "rescue discovery save");
        ++writes;
    };
    g.begin(Salvo);
    g.mobs.clear();
    auto& a = g.assist;
    a.change(Phase::Captive);
    a.captive = g.pos;
    g.assistEncounter();
    verify(a.phase == Phase::Banner && writes == 1, "touch activates assist");
    g.dashCD = 50;
    for (int i = 0; i < cutInTicks; ++i)
        g.stepFrame({{1, 0}, true});
    verify(g.tick == 0 && g.dashCD == 50 && a.phase == Phase::Active && a.remaining == 1800,
           "cut-in must freeze simulation");
    auto dart = [&](Vec p) { g.darts.push_back({p, {}, 99, 4, 0, 0, 10}); };
    auto step = [&] { ++g.tick; g.assistCombat(); };
    step();
    while (a.age < jumpTicks)
        step();
    g.spawn(7, a.landing);
    g.spawn(swarmKinds, a.landing);
    g.spawn(ender, a.landing);
    g.spawn(0, a.landing + Vec{190, 0});
    dart(a.landing);
    dart(a.landing + Vec{190, 0});
    step();
    verify(!g.mobs[0].live() && g.mobs[3].live() && g.darts.size() == 1 &&
           std::abs(g.mobs[1].hp - .92f * g.mobs[1].total) < .01f && g.mobs[2].hp == g.mobs[2].total,
           "blue landing circle and boss health");
    g.processFallen();
    verify(g.stats.kills == 1 && g.darts.size() == 1, "burner death suppression");
    g.mobs.clear();
    g.darts.clear();
    Vec lane = mix(a.rear, a.fist, .6f);
    g.spawn(1, lane);
    g.spawn(swarmKinds, lane);
    dart(lane);
    while (a.age < chargeTicks)
        step();
    verify(g.mobs[0].live() && g.darts.size() == 1, "charge telegraph harmless");
    while (a.age < chargeTicks + slideTicks)
        step();
    verify(!g.mobs[0].live() && g.mobs[1].total - g.mobs[1].hp == 450 && g.darts.empty(),
           "swept punch hits once");
    g.mobs.clear();
    for (int i = a.age; i < 30 * hz; ++i)
        step();
    verify(a.phase == Phase::Extract && a.gifts == 0, "vine departure");
    for (int i = 0; i < vineTicks; ++i)
        step();
    verify(a.phase == Phase::Idle && a.gifts == 1 && g.slotCount == 1 && g.hp == g.maxHp,
           "reward independent of weapon slots");
    step();
    while (a.fruit.age < bounceTicks - 1)
        step();
    g.spawn(0, a.fruit.end);
    g.spawn(swarmKinds, a.fruit.end);
    dart(a.fruit.end);
    step();
    verify(!g.mobs.front().live() && g.darts.empty() && g.mobs[1].total - g.mobs[1].hp == 220,
           "bunch blast");
    while (a.fruit.age < bounceTicks + scatterTicks - 1)
        step();
    Vec tip = a.fruit.banana(1);
    g.spawn(3, tip);
    g.spawn(swarmKinds, tip);
    dart(tip);
    step();
    verify(!g.mobs[2].live() && g.darts.empty() && g.mobs[3].total - g.mobs[3].hp == 78,
           "ring blast");
    a.change(Phase::Captive);
    g.assistEncounter();
    verify(writes == 1 && a.phase == Phase::Banner, "repeat discovery");
    a.change(Phase::Extract);
    for (int i = 0; i < vineTicks; ++i)
        step();
    verify(a.gifts == 1, "repeat rescue must not stack");
    g.page = Page::Results;
    g.begin();
    verify(!g.assist.gifts && g.profile.assists == 1, "only discovery persists");
}
void checkRerolls() {
    for (int count = 0; count <= 3; ++count) {
        Profile p;
        if (count) {
            p.marks = rerollCosts[count - 1];
            verify(rerollLimit(p.marks - 1) == count - 1, "milestone off by one");
        }
        for (int seed = 1; seed <= 64; ++seed) {
            Game g(seed, p, false);
            g.begin(Salvo);
            const int weapons = 1 + seed % bays;
            for (int i = 1; i < weapons; ++i)
                g.grant(i);
            verify(g.rerolls == count && !g.reroll(), "rerolls outside draft");
            g.prepareCards();
            for (int n = count; n > 0; --n) {
                const auto old = g.cards;
                verify(g.reroll() && g.page == Page::Choice && g.rerolls == n - 1, "reroll debit");
                array<bool, weaponCount> seen{};
                for (auto card : old)
                    seen[card.w] = true;
                for (auto card : g.cards) {
                    verify(card.w >= 0 && card.w < p.unlocked() && !seen[card.w], "replacement pool");
                    seen[card.w] = true;
                    verify(card.tier == g.mounts[card.w].rank + 1 && (weapons < bays || card.tier > 1),
                           "invalid reroll rank or slot");
                }
                verify(g.tick == 0 && g.slotCount == weapons && g.profile.marks == p.marks, "free redraw");
            }
            const auto state = g.rng.s;
            verify(!g.reroll() && g.rng.s == state, "exhausted draw changed RNG");
            g.choose(1);
            g.prepareCards();
            verify(!g.reroll() && !g.rerolls, "no mid-run recharge");
            g.choose(0);
            g.end("Test");
            g.begin();
            verify(g.rerolls == rerollLimit(g.profile.marks), "refresh on replay");
        }
    }
}
void checkStrike() {
    Game g(20);
    g.begin();
    g.mobs.clear();
    g.framing = {115, -80};
    const Vec mid = g.pos + g.framing;
    for (int kind = 0; kind < swarmKinds; ++kind)
        g.spawn(kind, mid + Vec{kind & 1 ? -639.f : 639.f, kind & 2 ? -359.f : 359.f});
    g.spawn(0, mid + Vec{704, 0});
    g.spawn(swarmKinds, mid + Vec{750, 0});
    g.spawn(sovereign, mid);
    g.spawn(ender, mid);
    for (auto& m : g.mobs)
        m.hp = (m.total = 1000) * .6f;
    g.darts.push_back({mid, {}, 50, 5, 0, 0, 10});
    for (int i = 1; i <= 5; ++i) {
        g.loot.push_back({Item::Friend, g.pos, {}, 1, 0, false});
        g.moveLoot();
        verify(g.flight == (i == 5 ? 0 : -1), "rescue threshold");
    }
    for (int i = 1; i < strikeTick; ++i)
        g.supportRun();
    verify(g.mobs.front().live(), "premature strike");
    g.supportRun();
    g.processFallen();
    verify(g.stats.kills == swarmKinds && g.loot.size() == swarmKinds + 1 && g.darts.empty(),
           "strike scoring, drops or projectile clear");
    for (int i = strikeTick; i < sortieTicks; ++i)
        g.supportRun();
    verify(g.mobs.size() == 4 && g.mobs[0].hp == 600 && g.mobs[1].hp == 450 &&
           g.mobs[2].hp == 450 && g.mobs[3].hp == 600, "strike bounds, boss percentage or immunity");
    g.mobs[2].hp = 100;
    g.flight = strikeTick - 1;
    g.supportRun();
    g.processFallen();
    verify(g.stats.crowned && g.mobs.size() == 1 && g.mobs.front().kind == ender, "airstrike victory");
}
void checkArsenal() {
    for (int w = 0; w < weaponCount; ++w) {
        for (int rank = 6; rank <= 14; ++rank) {
            Game g(73);
            g.begin(w);
            g.mobs.clear();
            g.fx.clear();
            for (int j = 1; j < rank; ++j)
                g.grant(w);
            for (int j = 0; j < 4; ++j) {
                g.spawn(0, {350.f + 48 * j, 0});
                g.mobs.back().hp = 10000;
            }
            g.indexMobs();
            g.fireWeapons();
            auto shots = [&](Shot type) {
                return std::count_if(g.shots.begin(), g.shots.end(), [=](auto& a) { return a.type == type; });
            };
            auto effects = [&](Effect type) {
                return std::count_if(g.fx.begin(), g.fx.end(), [=](auto& a) { return a.type == type; });
            };
            auto fields = [&](Hazard type) {
                return std::count_if(g.fields.begin(), g.fields.end(), [=](auto& f) { return f.type == type; });
            };
            verify(g.mounts[w].aux > 0 && g.mounts[w].bursts == 0, "independent special range");
            const int missiles = w == Salvo ? 5 : 0;
            const int petals = w == Vortex ? 14 : 0;
            verify(shots(Shot::Missile) == missiles + (rank >= 9 ? 2 + (rank - 9) / 4 : 0), "Escort");
            verify(shots(Shot::Petal) == petals + (rank >= 10 ? 6 + 2 * ((rank - 10) / 4) : 0), "Starburst");
            verify(fields(Hazard::Mine) == (rank >= 7 ? 1 + (rank - 7) / 4 : 0), "Tripwire");
            const int arcs = rank < 8 ? 0 : rank < 12 ? 3 : 4;
            verify(effects(Effect::Arc) == arcs + (w == Circuit ? 5 : 0), "Flashover");
            for (int j = 0; j < arcs; ++j)
                verify(g.mobs[j].hp <= 9962 && std::any_of(g.fx.begin(), g.fx.end(), [&](auto& fx) {
                    return fx.type == Effect::Arc && fx.b.x == g.mobs[j].p.x;
                }), "lightning endpoint damage");
            switch (w) {
                case Nova: verify(fields(Hazard::Bomb) == 3, "Express mail"); break;
                case Razor: verify(shots(Shot::Disc) == 6, "Saw ballet"); break;
                case Lance: verify(effects(Effect::Beam) == 4, "Dead center"); break;
                case Comet: verify(shots(Shot::Fireball) == 20, "Crush"); break;
                case Beacon: verify(effects(Effect::Beam) == 3, "Standing ovation"); break;
                case Hive: verify(shots(Shot::Wasp) == 7, "The ambush"); break;
                case Flare: verify(fields(Hazard::Flare) == 6, "Sundial"); break;
            }
        }
    }
    Game g(112);
    g.begin(Lance);
    g.mobs.clear();
    for (int i = 0; i < 7; ++i)
        g.grant(Lance);
    g.fireWeapons();
    verify(g.fields.size() == 1 && g.fields[0].p.len() > 50 && !g.mounts[Lance].aux, "mine without targets");
    g.spawn(0, g.fields[0].p);
    g.indexMobs();
    for (int i = 0; i < 14; ++i)
        g.moveHazards();
    verify(g.mobs[0].live(), "mine arming");
    g.moveHazards();
    verify(g.fields.empty() && !g.mobs[0].live(), "armed mine damage");

    g.mobs.clear();
    g.spawn(0, {65, 0});
    g.grant(Salvo);
    for (int j = 1; j < 7; ++j)
        g.grant(Salvo);
    g.indexMobs();
    g.fireWeapons();
    verify(!g.mobs[0].live() && g.fields.size() == 1, "later slot skipped after kill");
    g.darts.push_back({{}, {}, 20, 6, 0, 0, 12});
    g.beam({}, {123, 0}, 3, 2, true);
    const int hp = g.hp;
    g.moveHazards();
    verify(g.darts.empty() && g.hp == hp, "intercepted bullet damaged player");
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
void checkGamepad(Screen& screen, Audio& audio) {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    Game g(118);
    Controller c{g, screen, audio, {}};
    auto pump = [&] { c.pump(); };
    pump();
    int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 0);
    verify(index >= 0, "virtual pad creation");
    auto* pad = SDL_JoystickOpen(index);
    verify(pad != nullptr, "virtual device access");
    pump();
    c.tick();
    verify(c.ui.pad.active, "controller hotplug");
    auto axis = [&](int which, int value) {
        verify(SDL_JoystickSetVirtualAxis(pad, which, Sint16(value)) == 0, "set stick");
        pump();
        c.tick();
    };
    auto press = [&](int which) {
        for (int value : {1, 0}) {
            verify(SDL_JoystickSetVirtualButton(pad, which, value) == 0, "set button");
            pump();
        }
    };
    axis(SDL_CONTROLLER_AXIS_LEFTY, -32000);
    verify(c.ui.index == 3, "stick menu navigation");
    axis(SDL_CONTROLLER_AXIS_LEFTY, 0);
    press(SDL_CONTROLLER_BUTTON_A);
    verify(g.page == Page::Assists, "open assists");
    press(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    verify(c.ui.partner == 1, "pad roster");
    press(SDL_CONTROLLER_BUTTON_B);
    verify(g.page == Page::Title, "back");
    press(SDL_CONTROLLER_BUTTON_A);
    verify(g.page == Page::Combat, "pad launch");
    Vec from = g.pos;
    axis(SDL_CONTROLLER_AXIS_LEFTX, 3600);
    verify((g.pos - from).sq() == 0, "drift dead zone");
    axis(SDL_CONTROLLER_AXIS_LEFTX, 19000);
    auto slow = g.vel.len();
    verify(slow > 1 && slow < 25, "proportional speed");
    axis(SDL_CONTROLLER_AXIS_LEFTX, 32000);
    axis(SDL_CONTROLLER_AXIS_RIGHTY, -31000);
    verify(g.vel.x > slow && g.vel.y == 0, "only the left stick steers");
    g.mobs.clear();
    g.spawn(0, g.pos + Vec{60, 0});
    g.spawn(0, g.pos + Vec{0, -210});
    g.indexMobs();
    g.aim = {0, -1};
    g.fireWeapons();
    verify(g.aim.x > .99f, "auto-target nearer moth even with right stick held towards another");
    axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 32767);
    verify(g.dash > 0 && g.dashDir.x > .99f, "trigger dash follows movement");
    press(SDL_CONTROLLER_BUTTON_START);
    verify(c.ui.paused, "start pauses");
    c.tick();
    press(SDL_CONTROLLER_BUTTON_B);
    verify(!c.ui.paused, "back resumes");
    g.prepareCards();
    g.rerolls = 2;
    int before = g.choice;
    for (int i = 0; i < 32; ++i)
        c.tick();
    verify(g.choice == before, "held sticks do not change a fresh draft");
    axis(SDL_CONTROLLER_AXIS_LEFTX, 0);
    axis(SDL_CONTROLLER_AXIS_RIGHTY, 0);
    axis(SDL_CONTROLLER_AXIS_RIGHTX, 32000);
    verify(g.choice == (before + 1) % 3, "right stick navigates menus");
    axis(SDL_CONTROLLER_AXIS_RIGHTX, 0);
    press(SDL_CONTROLLER_BUTTON_X);
    verify(g.rerolls == 1, "pad reroll");
    before = g.choice;
    press(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    verify(g.choice == (before + 1) % 3, "pad card selection");
    press(SDL_CONTROLLER_BUTTON_A);
    verify(g.page == Page::Combat, "pad equip");
    SDL_JoystickClose(pad);
    verify(SDL_JoystickDetachVirtual(index) == 0, "unplug controller");
    pump();
    verify(c.ui.paused && !c.ui.pad.active, "disconnect pauses and restores local controls");
    index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 0);
    pad = SDL_JoystickOpen(index);
    verify(pad != nullptr, "reconnect controller");
    pump();
    press(SDL_CONTROLLER_BUTTON_START);
    verify(!c.ui.paused && c.ui.pad.active, "resume with replacement pad");
    c.ui.touch = true;
    c.finger(SDL_FINGERDOWN, 12, {130, 500});
    verify(!c.ui.pad.active && c.ui.steering, "touch takes over");
    axis(SDL_CONTROLLER_AXIS_RIGHTX, 32000);
    verify(!c.ui.pad.active && c.ui.steering, "right stick never takes over touch in combat");
    c.finger(SDL_FINGERUP, 12, {130, 500});
    SDL_JoystickClose(pad);
    SDL_JoystickDetachVirtual(index);
    pump();
    SDL_ResetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS);
}
int main(int argc, char **argv) {
    verify(argc >= 2, "missing assets");
    checkAssists();
    checkRerolls();
    checkStrike();
    checkArsenal();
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
    checkGamepad(screen, audio);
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
    g.profile.marks = 250;
    g.rerolls = 3;
    c.key(SDLK_r);
    verify(g.page == Page::Choice && g.rerolls == 2 && g.tick == t, "R key");
    c.mouse(rerollPad.mid(), true);
    verify(g.page == Page::Choice && g.rerolls == 1, "click redraw");
    wait(1);
    show("reroll");
    card = g.cards[2];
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
    tap(titleButtons[3].mid());
    verify(g.page == Page::Assists, "touch assist roster");
    tap(assistNext.mid());
    verify(c.ui.partner == 1, "touch next assist");
    tap(assistPrev.mid());
    verify(c.ui.partner == 0, "touch previous assist");
    c.key(SDLK_RIGHT);
    verify(c.ui.partner == 1, "keyboard assist selection");
    tap(assistTry.mid());
    verify(g.assist.spec().id == Partner::Powdur, "practice selected guest");
    verify(g.page == Page::Combat && g.assist.practice, "touch practice");
    const auto before = g.profile;
    g.pos = g.assist.captive;
    for (int i = 0; i < 3000 && g.page == Page::Combat; ++i)
        g.stepFrame();
    verify(g.page == Page::Assists && before.assists == g.profile.assists &&
           before.runs == g.profile.runs && before.marks == g.profile.marks, "practice isolation");
    tap(assistNext.mid());
    verify(c.ui.partner == 2, "touch Rexworth entry");
    tap(assistTry.mid());
    verify(g.assist.spec().id == Partner::Rexworth && g.assist.practice, "touch Rexworth practice");
    g.pos = g.assist.captive;
    for (int i = 0; i < 3000 && g.page == Page::Combat; ++i)
        g.stepFrame();
    verify(g.page == Page::Assists && before.assists == g.profile.assists &&
           before.runs == g.profile.runs && before.marks == g.profile.marks, "Rexworth practice isolation");
    tap(assistNext.mid());
    verify(c.ui.partner == 3, "touch Ember entry");
    tap(assistTry.mid());
    verify(g.assist.spec().id == Partner::Ember && g.assist.practice, "touch Ember practice");
    g.pos = g.assist.captive;
    for (int i = 0; i < 3000 && g.page == Page::Combat; ++i)
        g.stepFrame();
    verify(g.page == Page::Assists && before.assists == g.profile.assists &&
           before.runs == g.profile.runs && before.marks == g.profile.marks, "Ember practice isolation");
    tap(assistBack.mid());
    tap(titleButtons[1].mid());
    tap(armoryBox(7).mid());
    verify(g.page == Page::Hangar && c.ui.hangar == 7, "touch armory");
    show("armory");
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
    tap(rerollPad.mid());
    tap(rerollPad.mid());
    verify(g.rerolls == 2 && g.page == Page::Choice, "one charge per touch redraw");
    wait(1);
    show("touch-reroll");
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
    c.ui.touch = false;
    g.begin();
    g.mobs.clear();
    g.bannerTtl = 0;
    g.spawn(3, {135, 56});
    g.spawn(3, {238, -22});
    g.spawn(3, {391, 50});
    g.indexMobs();
    g.grant(Circuit);
    while (g.mounts[Circuit].rank < 8)
        g.grant(Circuit);
    g.fireWeapons();
    g.tick += 3;
    show("augments");
    std::puts("Player checks passed.");
}
