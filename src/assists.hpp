// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "types.hpp"

namespace mf {
// Stable save bits. Roster ordering can change independently of an existing save.
enum class Partner { BananaJuju };
struct AssistSpec {
    Partner id;
    u32 bit;
    const char *name, *subtitle, *gift, *moves, *perk;
    int duration;
    u32 color;
};
inline constexpr array assistRoster{
    AssistSpec{Partner::BananaJuju, 1u, "Banana Juju", "All together Banana Bros!", "Banana Blossom",
               "Juju slams the blue circle for 8% of a boss's maximum health. Her husband punches through the golden lane.",
               "Every four seconds a bunch bounces three times and bursts into eight exploding bananas.",
               30 * hz, 0xffdc36}
};
constexpr int assistCount = int(assistRoster.size());
enum class RescuePhase { Idle, Captive, Banner, Active, Extract };
constexpr int cutInTicks = 144, vineTicks = 78, jumpTicks = 56, leapPeriod = 104;
constexpr int chargeTicks = hz, slideTicks = 18, punchPeriod = 132;
constexpr float slamRadius = 134, punchRadius = 58;
constexpr int bounceTicks = 84, scatterTicks = 40, bananaCount = 8;
struct Blossom {
    int age = -1, cooldown = 0;
    Vec start{}, end{};
    float angle = 0;
    Vec bunch() const { return mix(start, end, sat(float(age) / bounceTicks)); }
    Vec banana(int i) const {
        return end + polar(angle + tau * i / bananaCount, 158 * sat(float(age - bounceTicks) / scatterTicks));
    }
};
struct Assist {
    RescuePhase phase = RescuePhase::Idle;
    int index = 0, age = 0, remaining = 0, offered = 0, budget = 0, rollWave = 0, lastKills = 0, signalAt = 0;
    u32 gifts = 0, seen = 0;
    bool practice = false;
    Rng rng{};
    Vec anchor{}, captive{}, juju{}, launch{}, landing{}, boxer{}, rear{}, fist{};
    Blossom fruit;
    const AssistSpec& spec() const { return assistRoster[index]; }
    int jump() const { return age % leapPeriod; }
    int punch() const { return age % punchPeriod; }
    void change(RescuePhase p) { phase = p; age = 0; }
};
} // namespace mf
