// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

namespace mf {
using std::array;
using std::clamp;
using std::max;
using std::min;
using std::string;
using std::string_view;
using std::vector;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

constexpr float pi = 3.14159265359f, tau = 2 * pi;
constexpr int hz = 60;
constexpr float step = 1.f / hz;
constexpr int width = 1280, height = 720;
constexpr int idleFrame = 16; // Eight side steps, four forward, four rear, then standing.

struct Vec {
    float x = 0, y = 0;
    constexpr Vec operator-() const { return {-x, -y}; }
    constexpr Vec operator+(Vec b) const { return {x + b.x, y + b.y}; }
    constexpr Vec operator-(Vec b) const { return {x - b.x, y - b.y}; }
    constexpr Vec operator*(float f) const { return {x * f, y * f}; }
    constexpr Vec operator/(float f) const { return {x / f, y / f}; }
    Vec& operator+=(Vec b) {
        x += b.x;
        y += b.y;
        return *this;
    }
    Vec& operator-=(Vec b) {
        x -= b.x;
        y -= b.y;
        return *this;
    }
    Vec& operator*=(float f) {
        x *= f;
        y *= f;
        return *this;
    }
    constexpr float dot(Vec b) const { return x * b.x + y * b.y; }
    constexpr float sq() const { return dot(*this); }
    float len() const { return std::sqrt(sq()); }
    constexpr Vec perp() const { return {-y, x}; }
    Vec unit() const {
        auto d = len();
        return d > 0.00001f ? *this / d : Vec{1, 0};
    }
    Vec limit(float l) const { return sq() > l * l ? unit() * l : *this; }
    Vec rot(float a) const { return *this * std::cos(a) + perp() * std::sin(a); }
    float angle() const { return std::atan2(y, x); }
};
constexpr Vec center{width / 2, height / 2};
inline Vec polar(float a, float r = 1) {
    return {r * std::cos(a), r * std::sin(a)};
}
inline float wrap(float f, float d) {
    return f - std::floor(f / d) * d;
}
inline float sat(float x) {
    return clamp(x, 0.f, 1.f);
}
template <class T> inline T mix(T a, T b, float t) {
    return a + (b - a) * t;
}
inline float sqr(float x) {
    return x * x;
}
inline float smooth(float x) {
    x = sat(x);
    return x * x * (3 - 2 * x);
}
inline float segdist2(Vec p, Vec a, Vec b) {
    Vec ab = b - a;
    float t = sat((p - a).dot(ab) / max(.00001f, ab.sq()));
    return (p - a - ab * t).sq();
}
inline u32 hash32(u32 x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}
inline float noise(u32 x) {
    return (hash32(x) >> 8) * (1.f / 16777216);
}
struct Rng {
    u32 s = 1;
    u32 next() { return hash32(s += 0x9e3779b9u); }
    float f() { return float(next() >> 8) * (1.f / 16777216); }
    int n(int end) { return int((u64(next()) * u32(end)) >> 32); }
    float range(float a, float b) { return mix(a, b, f()); }
    Vec dir() { return polar(range(-pi, pi)); }
};

template <class... Args> inline string fmt(const char* format, Args... args) {
    char text[512];
    int n = std::snprintf(text, sizeof(text), format, args...);
    return string(text, clamp(n, 0, 511));
}
inline string clockText(int secs) {
    return fmt("%02d:%02d", secs / 60, secs % 60);
}

// All game times use integer ticks. A decision panel freezes run time.
constexpr int sunTick = 25 * 60 * hz, limitTick = 35 * 60 * hz, deathTick = 52 * hz;
constexpr int titleTime = 12 * hz, choiceTime = 4 * hz, resultsTime = 13 * hz;
constexpr int finaleTicks = 64, sortieTicks = 151, strikeTick = 63;
constexpr int swarmKinds = 12, bosses = 6, sovereign = swarmKinds + 4, ender = sovereign + 1;
constexpr int enemyKinds = swarmKinds + bosses;
enum Weapon { Salvo, Nova, Razor, Circuit, Lance, Comet, Beacon, Vortex, Hive, Flare, weaponCount };
constexpr int bays = 6;
enum class Page { Title, Combat, Choice, Results, Hangar, FieldGuide, Assists };
enum class Effect { Pop, Sparks, Rocket, Arc, Beam, Ring, Pulse, Trail, Streak, Blast, Warp, Ping, NovaRing };
enum class Shot { Missile, Needle, Disc, Fireball, Petal, Satellite, Wasp, Shrapnel };
// Gameplay markers use a shared palette independently of character and weapon art.
constexpr u32 friendlyBlue = 0x38aeff, hostileRed = 0xff2954;
enum class Hazard { Aim, Mine, Bomb, Acid, Well, Flare, Ember, Rift };
enum class Sound {
    Launch,
    Volley,
    Ping,
    Arc,
    Beam,
    Saw,
    Burst,
    Hit,
    Pickup,
    Level,
    Select,
    Rescue,
    Lock,
    Impact,
    Alarm,
    Death,
    Dash,
    Reward,
    Tap,
    Flyby,
    AssistBanner,
    JujuJump,
    JujuSlam,
    Count
};
enum class Item { Crystal, Med, Friend, Vacuum, Shield };
struct EnemySpec {
    const char* name;
    u32 color;
    float speed, hp, radius;
    int damage;
    const char* notes;
};
extern const array<EnemySpec, enemyKinds> species;
struct Upgrade {
    const char *name, *description;
};
struct Blueprint {
    const char* name;
    u32 color;
    const char* tag;
    array<Upgrade, 5> ranks;
};
extern const array<Blueprint, weaponCount> blueprints;
const Upgrade& upgrade(int weapon, int tier);
struct Milestone {
    int cost;
    int weapon;
    const char *name, *desc;
};
extern const array<Milestone, 10> research;

constexpr array<int, 3> rerollCosts{20, 100, 250};
inline int rerollLimit(int cinders) {
    return int(std::count_if(rerollCosts.begin(), rerollCosts.end(), [=](int cost) { return cinders >= cost; }));
}

struct Profile {
    int runs = 0, best = 0, bestTime = 0, marks = 0, crowns = 0;
    u64 kills = 0, saved = 0;
    u32 discovered = 0, assists = 0;
    array<int, weaponCount> mastery{};
    int rank() const {
        int x = 0;
        for (auto& m : research)
            x += marks >= m.cost;
        return x;
    }
    bool nextMoon() const { return crowns > 0 && (runs & 1); }
    int unlocked() const {
        int n = 6;
        for (auto& m : research)
            n += marks >= m.cost && m.weapon >= 0;
        return n;
    }
};
bool loadProfile(const string& path, Profile& p);
bool saveProfile(const string& path, const Profile& p);
string defaultDir();

struct Enemy {
    int kind = 0, id = 0, age = 0, period = 0, act = 0, flash = 0, touch = 0, lockstep = 0;
    int stun = 0;
    Vec p{}, v{}, aim{};
    float hp = 0, total = 0, phase = 0, slow = 0;
    bool assisted = false;
    int lastPunch = -1;
    bool boss() const { return kind >= swarmKinds; }
    const EnemySpec& spec() const { return species[kind]; }
    float rad() const { return spec().radius; }
    bool live() const { return hp > 0; }
};
struct Dart {
    Vec p, v;
    int ttl;
    float radius;
    u32 color;
    float curl;
    int damage;
};
struct Ammo {
    Shot type;
    Vec p, v;
    float damage, radius;
    int life, age, pierce, tier, target, last;
    u32 color;
    float phase;
};
struct Ground {
    Hazard type;
    Vec p, end;
    int age, delay, duration;
    float radius, damage;
    u32 color;
    int tier;
};
struct Drop {
    Item type;
    Vec p, v;
    int count, age;
    bool magnet;
};
struct Fx {
    Effect type;
    Vec p, b;
    int start, duration;
    float size;
    u32 color, seed;
};
struct Message {
    string text;
    u32 color;
    int ttl;
};
struct Mount {
    int rank = 0, cooldown = 0, bursts = 0, aux = 0, mineCD = 0;
};
struct Card {
    int w = 0;
    int tier = 0;
};
struct Input {
    Vec move{};
    bool dash = false;
    Vec focus{};
};
struct Totals {
    int kills = 0, bosses = 0, level = 1, saved = 0, xp = 0, grazes = 0, chain = 0, bestChain = 0;
    int damage = 0, score = 0, awards = 0, prevRank = 0, prevBest = 0;
    u32 scanned = 0;
    bool crowned = false;
};
} // namespace mf
