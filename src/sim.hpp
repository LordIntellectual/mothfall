// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "types.hpp"
#include "assists.hpp"

namespace mf {
// A single writer owns the simulation. Render and sound only observe it.
struct Game {
    Assist assist;
    void rehearse(int index);
    void assistEncounter();
    void assistCombat();
    void assistBannerTick();
    Profile profile;
    Totals stats;
    Page page = Page::Title;
    int timer = titleTime, tick = 0, serial = 0, finalAge = -1;
    u32 seed;
    Rng rng;
    bool visuals = true, bloodMoon = false;
    Vec moonOrigin{};
    Vec focus{};
    Vec pos{}, vel{}, framing{}, aim = {1, 0}, steering = {1, 0}, dashDir = {1, 0};
    float stride = 0;
    int hp = 100, maxHp = 100, shield = 0, immune = 0, dash = 0, dashCD = 0;
    int hurt = 0, recoil = 0, shock = 0, face = 1, pose = 0, spawnCD = 0, nextBoss = 0;
    int chainTtl = 0, attract = 0, escortCD = 0, flight = -1;
    Vec flightOrigin{}, flightDir{};
    int wave = 0, nextRescue = 0, choice = 0, slotCount = 0, allyCount = 0;
    string banner, bannerSub, fate;
    int bannerTtl = 0, bannerDuration = 0;
    u32 bannerColor = 0;
    array<Mount, weaponCount> mounts{};
    array<int, bays> slots{};
    array<Card, 3> cards{};
    vector<Enemy> mobs;
    vector<Ammo> shots;
    vector<Dart> darts;
    vector<Ground> fields;
    vector<Drop> loot;
    vector<Fx> fx;
    vector<Message> toasts;
    vector<Sound> cues;
    std::function<void(const Profile&)> onSave;

    explicit Game(u32 start = 1, Profile data = {}, bool draw = true);
    int seconds() const { return tick / hz; }
    int required() const;
    int sector() const { return min(5, tick / (hz * 300)); }
    int waveNo() const { return tick / (hz * 30) + 1; }
    int reaperLeft() const { return max(0, (deathTick - finalAge + hz - 1) / hz); }
    int rerolls = 0;
    bool redrawn = false;
    bool reroll();
    int dashTicks() const { return profile.rank() >= 8 ? 120 : 150; }
    float dashCharge() const { return sat(1.f - float(dashCD) / dashTicks()); }
    int magnetRange() const;
    Vec fighter(int wing) const;
    void supportRun();
    bool inStrike(Vec p, float radius) const {
        const Vec d = p - pos - framing;
        return std::abs(d.x) <= center.x + radius && std::abs(d.y) <= center.y + radius;
    }
    Vec friendPos(int i) const;
    // A dash can still be moving on the tick its countdown reaches zero.
    int pilotFrame() const { return vel.sq() == 0 ? idleFrame : runFrame(); }
    int runFrame() const { return pose == 0 ? int(stride) % 8 : 8 + (pose - 1) * 4 + int(stride * .5f) % 4; }
    const Enemy* boss() const;
    void stepFrame(Input in = {});
    void begin(int weapon = -1);
    void enterTitle();
    void choose(int index);
    void end(string why);
    void notice(string title, string sub, u32 color, int duration = 165);
    void toast(string text, u32 color);
    void sfx(Sound s) {
        if (visuals)
            cues.push_back(s);
    }
    void effect(Effect shape, Vec p, Vec b, int ttl, float size, u32 color);
    void startFinal(bool beaten);
    void prepareCards(bool redraw = false);
    void grant(int w);
    void movePilot(Input in);
    void startMotion();
    void focusDraft();
    void menuTick();
    Vec movement(Input in);
    void moveLoot();
    void takeDamage(int amount, const char* source);
    void gainXP(int n);
    void heal(int n);
    // Encounter director
    void encounter();
    void migration(bool reverse);
    int moonAge() const {
        if (!bloodMoon || tick < hz * 39 || tick >= sunTick || finalAge >= 0)
            return -1;
        int age = (tick - hz * 39) % (hz * 90);
        return age < 10 * hz ? age : -1;
    }
    int moonPattern() const { return (int(hash32(seed) % 3) + (tick - 39 * hz) / (90 * hz)) % 3; }
    void moonAttack();
    void spawn(int k, Vec p);
    Vec offscreen(float angle, float extra = 0) const;
    void moveMobs();
    void moth(Enemy& m);
    void cryptid(Enemy& m);
    void fan(Vec origin, Vec direction, int count, float spread, float speed, u32 color, float curl = 0,
             int damage = 7, float radius = 5);
    void danger(Hazard shape, Vec p, Vec b, int delay, int ttl, float radius, float damage, u32 color,
                int tier = 0);
    void moveHazards();
    void processFallen();
    // Weapons and collision
    void fireWeapons();
    void overdrive(int w, Mount& mount, Vec focal);
    void discharge(int w, Mount& mount, Enemy& target);
    void moveShots();
    void hurtMob(Enemy& e, float damage);
    void detonate(Vec p, float r, float damage, u32 color, int tier = 0);
    void beam(Vec a, Vec b, float w, float damage, bool plasma = false);
    void spawnShot(Shot type, Vec p, Vec v, int ttl, float damage, float radius, u32 color, int tier,
                   int target = -1, int pierce = 1, float phase = 0);
    Enemy* nearest(Vec p, float radius, int exclude = -1);
    Enemy* findMob(int id);
    int clusterTarget(float maxRange);

    // Fixed grid in camera space, rebuilt once per tick after flight.
    static constexpr int cols = 32, rows = 24, cell = 80, maxMobs = 460;
    array<int, cols * rows> grid{};
    array<int, maxMobs> links{};
    int cellX(float x) const { return clamp(int((x - pos.x) / cell + cols / 2), 0, cols - 1); }
    int cellY(float y) const { return clamp(int((y - pos.y) / cell + rows / 2), 0, rows - 1); }
    void indexMobs();
    template <typename F> void nearby(Vec p, float range, F fn) {
        int x0 = cellX(p.x - range), x1 = cellX(p.x + range);
        int y0 = cellY(p.y - range), y1 = cellY(p.y + range);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                for (int i = grid[y * cols + x]; i >= 0; i = links[i])
                    if (mobs[i].live())
                        fn(mobs[i]);
    }
};
inline constexpr array<const char*, 6> districts = {"Lumen Docks",   "Cobalt Rail", "Orchid Relay",
                                                    "Ember Foundry", "Aurora Gate", "Solar Crown"};
inline constexpr array<u32, 6> ambientColors = {0x28e5ff, 0x6196ff, 0xff5dd7, 0xff753e, 0x47ffd0, 0xffb348};
} // namespace mf
