// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "types.hpp"

namespace mf {
// Stable save bits. Roster ordering can change independently of an existing save.
enum class Partner { BananaJuju, Powdur, Rexworth, Ember };
struct AssistSpec {
    Partner id;
    u32 bit;
    const char *name, *subtitle, *gift, *moves, *perk;
    int duration;
    u32 color;
};
inline constexpr array assistRoster{
    AssistSpec{Partner::BananaJuju, 1u, "Banana Juju", "All together Banana Bros!", "Banana Blossom",
               "Juju's Monkey Slam launches eight exploding bananas. "
               "Hubby winds up and lunges forward with a sweeping haymaker. "
               "Both attacks wipe out moths and projectiles.",
               "Every four seconds, the Blossom launches a bunch of bananas. "
               "It bounces three times, then bursts into eight exploding bananas.",
               30 * hz, 0xffdc36},
    AssistSpec{Partner::Powdur, 2u, "Powdur", "Yeah, and?", "#1 Black Vtuber Award",
               "Powdur skips through the swarm. Her mere presence makes weak-minded moths' heads explode "
               "into eight lilac shards. Bosses take rapid damage inside her aura.",
               "Every four seconds, Nightfire fires sixteen purple shards. Each direct kill releases eight "
               "lilac shards. Lilac shards never split.",
               30 * hz, 0xe1c8ff},
    AssistSpec{Partner::Rexworth, 8u, "Lord Rexworth", "Gentlemen don't fight. But when they do...",
               "Gentleman's Signet",
               "Rexworth fires his silver pistol in a 90-degree arc, then dashes through the swarm. "
               "Each round clears enemy fire and stops at the second moth.",
               "Every six seconds, Nightfire fires the same 41-round volley "
               "through the swarm.",
               30 * hz, 0x87ccff},
    AssistSpec{Partner::Ember, 4u, "Ember Paradox", "Queen of the Strays", "Ember's Rose",
               "Ember follows Nightfire and calls 32 Strays. The kittens pounce on moths, claw bosses "
               "and intercept enemy shots on contact.",
               "A beacon for all those who are lost. Four Strays follow it to you and fight by your side "
               "for the rest of the run.",
               30 * hz, 0xff8693}
};
constexpr int assistCount = int(assistRoster.size());
enum class RescuePhase { Idle, Captive, Banner, Active, Extract };
constexpr int cutInTicks = 144, vineTicks = 78, jumpTicks = 56, leapPeriod = 104;
constexpr int chargeTicks = hz, slideTicks = 18, punchPeriod = 132;
constexpr float slamRadius = 134, punchRadius = 58;
constexpr float bunchRadius = 105, bananaRadius = 72;
constexpr int bounceTicks = 84, scatterTicks = 40, bananaCount = 8;
struct BananaBurst {
    int age = -1, cooldown = 0;
    Vec start{}, end{};
    float angle = 0, spread = 158;
    Vec bunch() const { return mix(start, end, sat(float(age) / bounceTicks)); }
    Vec banana(int i, float progress) const {
        return end + polar(angle + tau * i / bananaCount, spread * progress);
    }
    Vec banana(int i) const {
        return banana(i, sat(float(age - bounceTicks) / scatterTicks));
    }
};
constexpr float auraRadius = 197.6f;
constexpr int auraInterval = 8, awardInterval = 4 * hz, skipTicks = 32;
enum class ShardOrigin { Award, Burst };
struct Shard {
    Vec p, velocity;
    int life;
    ShardOrigin origin;
};
struct PowdurState {
    Vec feet{}, goal{}, velocity{};
    int face = 1, cooldown = 0;
    vector<Shard> shards;
    vector<Vec> bursts;
};
constexpr float strayRadius = 15.f, packRange = 305.f, roseRange = 167.f;
struct Stray {
    Vec feet{}, velocity{}, offset{};
    int retarget = 0, face = 1, rest = 0;
    float stride = 0;
};
struct EmberState {
    Vec feet{}, velocity{};
    float stride = 0;
    int face = 1;
    array<Stray, 32> pack{};
    array<Stray, 4> guards{};
};
constexpr int rexDraw = 12, rexInterval = 8, rexWaves = 9;
constexpr int rexDashStart = rexDraw + (rexWaves - 1) * rexInterval + 1;
constexpr int rexCycle = 90, signetInterval = 6 * hz;
constexpr float rexLane = 21, roundSpeed = 760, roundRadius = 5;
struct SilverRound {
    Vec p, velocity;
    int life = 54, firstHit = -1;
};
struct RexworthState {
    Vec feet{}, start{}, end{};
    float aim = 0, signetAim = 0;
    int face = 1, cooldown = signetInterval;
    vector<SilverRound> rounds;
    Vec shoulder() const { return feet + Vec{face * 9.f, -45}; }
    Vec barrel(Vec axis, float recoil = 0) const {
        // Bend the elbow out when aiming overhead to keep the pistol clear of the halo.
        float bend = 11.f * smooth((-axis.y - .84f) / .16f);
        return shoulder() + axis * (31.f - recoil) + axis.perp() * (face * (bend - 4.5f));
    }
    Vec muzzle() const { return barrel(polar(aim)); }
};
struct Assist {
    RescuePhase phase = RescuePhase::Idle;
    int index = 0, age = 0, remaining = 0, offered = 0, budget = 0, rollWave = 0, lastKills = 0, signalAt = 0;
    u32 gifts = 0, seen = 0;
    bool practice = false;
    Rng rng{};
    Vec captive{}, juju{}, launch{}, landing{}, boxer{}, rear{}, fist{};
    // A repeat rescue can overlap the previous reward's firing cycle.
    BananaBurst fruit, slamFruit;
    PowdurState powdur;
    EmberState ember;
    RexworthState rex;
    const AssistSpec& spec() const { return assistRoster[index]; }
    int jump() const { return age % leapPeriod; }
    int punch() const { return age % punchPeriod; }
    void change(RescuePhase p) { phase = p; age = 0; }
};
} // namespace mf
