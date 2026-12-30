// SPDX-License-Identifier: MPL-2.0
#include "sim.hpp"
#include <utility>

namespace mf {
Game::Game(u32 start, Profile data, bool draw) : profile(data), seed(start), rng{start}, visuals(draw) {
    mobs.reserve(maxMobs);
    shots.reserve(512);
    darts.reserve(1024);
    fields.reserve(128);
    loot.reserve(600);
    if (visuals)
        fx.reserve(1024);
    grid.fill(-1);
}
void Game::effect(Effect shape, Vec p, Vec b, int ttl, float size, u32 color) {
    if (!visuals)
        return;
    if (fx.size() >= 1100 && ttl < 30 && shape != Effect::Arc && shape != Effect::Beam)
        return;
    u32 id = hash32(u32(tick) * 32771u + u32(fx.size()));
    fx.push_back({shape, p, b, tick, ttl, size, color, id});
}
void Game::notice(string title, string sub, u32 color, int duration) {
    banner = std::move(title);
    bannerSub = std::move(sub);
    bannerColor = color;
    bannerTtl = bannerDuration = duration;
}
void Game::toast(string text, u32 color) {
    if (!visuals)
        return;
    if (toasts.size() >= 3)
        toasts.erase(toasts.begin());
    toasts.push_back({std::move(text), color, 172});
}
int Game::required() const {
    int l = stats.level;
    return 32 + l * 6 + l * l * 2;
}
int Game::magnetRange() const {
    return 163 + min(42, stats.saved * 5) + (profile.rank() >= 6 ? 55 : 0);
}
Vec Game::friendPos(int i) const {
    float a = tick * .014f + tau * i / max(1, allyCount);
    return pos + Vec{std::cos(a) * 79, std::sin(a) * 49 + 13};
}
const Enemy* Game::boss() const {
    for (auto& m : mobs)
        if (m.boss() && m.live())
            return &m;
    return nullptr;
}
void Game::enterTitle() {
    if (page == Page::Results || page == Page::Combat || page == Page::Choice) {
        Game fresh(rng.s, profile, visuals);
        fresh.onSave = std::move(onSave);
        *this = std::move(fresh);
    }
    page = Page::Title;
    timer = titleTime;
}
void Game::begin(int weapon) {
    if (page != Page::Title && page != Page::Results)
        return;
    // A fresh run has no objects, countdowns or steering inherited from the last.
    Game fresh(rng.next(), profile, visuals);
    fresh.onSave = std::move(onSave);
    *this = std::move(fresh);
    page = Page::Combat;
    timer = 0;
    bloodMoon = profile.nextMoon();
    rerolls = rerollLimit(profile.marks);
    maxHp = hp = 100 + (profile.rank() >= 4 ? 20 : 0);
    if (profile.rank() >= 2)
        allyCount = 1;
    if (profile.rank() >= 9)
        shield = 25;
    stats.prevBest = profile.best;
    stats.prevRank = profile.rank();
    int w = weapon >= 0 && weapon < weaponCount ? weapon : rng.n(profile.unlocked());
    grant(w);
    if (profile.rank() >= 10) {
        int second = rng.n(profile.unlocked() - 1);
        grant(second + (second >= w));
    }
    nextBoss = 150 * hz;
    nextRescue = hz * 13;
    assist.rng.s = hash32(seed ^ 0xbaa4a);
    assist.budget = 2 + assist.rng.n(2);
    startMotion();
    if (bloodMoon)
        notice("BLOOD MOON", string(blueprints[w].name) + "   /   +25% CINDERS", 0xff6879, 204);
    else
        notice("LUMEN DOCKS", string("DEPLOYED   /   ") + blueprints[w].name, 0x43ecff, 156);
    for (int i = 0; i < 28; ++i) {
        float a = (i + rng.f()) * tau / 28;
        spawn(rng.n(3), offscreen(a, rng.range(0, 52)));
    }
    sfx(Sound::Launch);
    effect(Effect::Warp, pos, {}, 54, 165, 0xff4746);
}
void Game::grant(int w) {
    auto& m = mounts[w];
    if (!m.rank) {
        if (slotCount >= bays)
            return;
        slots[slotCount++] = w;
    }
    ++m.rank;
    if (m.rank >= 6)
        m.aux = 0;
    if (m.rank >= 7 && (m.rank - 7) % 4 == 0)
        m.mineCD = 0;
    m.cooldown = min(m.cooldown, 5);
}
bool Game::reroll() {
    if (page != Page::Choice || rerolls <= 0)
        return false;
    --rerolls;
    prepareCards(true);
    return true;
}
void Game::prepareCards(bool redraw) {
    redrawn = redraw;
    page = Page::Choice;
    timer = choiceTime;
    int available = profile.unlocked();
    array<float, weaponCount> weights{};
    // Even with all bays full there are six legal weapons. A redraw can
    // exclude all three old cards. Prefer one upgrade whenever possible.
    static_assert(bays >= 6);
    bool hasUpgrade = false;
    for (int w = 0; w < available; ++w) {
        int r = mounts[w].rank;
        if (r == 0 && slotCount >= bays)
            continue;
        if (redraw && std::any_of(cards.begin(), cards.end(), [w](Card c) { return c.w == w; }))
            continue;
        hasUpgrade |= r > 0;
        weights[w] = r == 0 ? 1.f : r >= 5 ? .40f : 1.6f;
    }
    for (int i = 0; i < 3; ++i) {
        float total = 0;
        for (int w = 0; w < available; ++w)
            if (!hasUpgrade || i > 0 || mounts[w].rank > 0)
                total += weights[w];
        float pick = rng.f() * total;
        for (int w = 0; w < available; ++w) {
            if (weights[w] <= 0 || (hasUpgrade && i == 0 && mounts[w].rank == 0))
                continue;
            pick -= weights[w];
            cards[i] = {w, mounts[w].rank + 1};
            if (pick <= 0)
                break;
        }
        weights[cards[i].w] = 0;
    }
    std::swap(cards[0], cards[rng.n(3)]);
    sfx(Sound::Level);
    focusDraft();
}
void Game::choose(int index) {
    if (page != Page::Choice || index < 0 || index >= 3)
        return;
    auto [w, r] = cards[index];
    grant(w);
    timer = 0;
    page = Page::Combat;
    heal(3);
    immune = max(immune, 26);
    auto& info = blueprints[w];
    sfx(Sound::Select);
    effect(Effect::Ring, pos, {}, 33, 142, info.color);
    string name = upgrade(w, r).name;
    toast(string(info.name) + "  /  " + name, info.color);
}
void Game::gainXP(int n) {
    stats.xp += n;
    stats.score += n * 2;
}
void Game::heal(int n) {
    hp = min(maxHp, hp + n);
}
void Game::takeDamage(int amount, const char* source) {
    if (assist.practice || immune > 0 || hp <= 0 || dash > 0)
        return;
    int guard = min(amount, shield);
    shield -= guard;
    hp = max(0, hp - amount + guard);
    stats.damage += amount - guard;
    if (amount > guard) {
        stats.chain = 0;
        chainTtl = 0;
    }
    immune = 59;
    hurt = 24;
    shock = max(shock, 13);
    sfx(Sound::Hit);
    effect(Effect::Ring, pos, {}, 22, 61, guard ? 0x72fbff : 0xff4237);
    if (hp == 0)
        fate = finalAge >= 0 ? species[ender].name : source;
}
void Game::end(string why) {
    if (page == Page::Results)
        return;
    hp = 0;
    page = Page::Results;
    timer = resultsTime;
    fate = std::move(why);
    stats.score += stats.saved * 250 + seconds() * 5 + (stats.crowned ? 30000 : 0);
    stats.awards = 5 + stats.kills / 680 + stats.saved / 4 + stats.bosses * 3 + (stats.crowned ? 15 : 0);
    if (bloodMoon)
        stats.awards += stats.awards / 4;
    profile.marks = min(2000000000, profile.marks + stats.awards);
    profile.best = max(profile.best, stats.score);
    profile.bestTime = max(profile.bestTime, seconds());
    profile.kills += stats.kills;
    profile.saved += stats.saved;
    profile.crowns += int(stats.crowned);
    profile.discovered |= stats.scanned;
    for (int w = 0; w < weaponCount; ++w)
        profile.mastery[w] = max(profile.mastery[w], mounts[w].rank);
    ++profile.runs;
    if (onSave)
        onSave(profile);
    sfx(Sound::Death);
}
void Game::startFinal(bool beaten) {
    if (finalAge >= 0)
        return;
    if (assist.phase == RescuePhase::Captive)
        assist.change(RescuePhase::Idle);
    finalAge = 0;
    stats.crowned = beaten;
    flight = -1;
    for (auto& m : mobs)
        if (m.live())
            effect(Effect::Pop, m.p, {}, 32, m.rad() * 2, 0xe897ff);
    mobs.clear();
    grid.fill(-1);
    darts.clear();
    fields.clear();
    loot.clear();
    shots.clear();
    spawn(ender, offscreen(-pi / 2));
    notice("THE LAST LIGHT", beaten ? "CROWN BROKEN   /   REAPER INBOUND" : "TIME LIMIT   /   REAPER INBOUND",
           0xff73b6, 230);
    effect(Effect::NovaRing, pos, {}, 65, 720, 0xff79e1);
    sfx(Sound::Alarm);
}
void Game::stepFrame(Input in) {
    cues.clear();
    if (page != Page::Combat) {
        menuTick();
        return;
    }
    if (assist.phase == RescuePhase::Banner) {
        assistBannerTick();
        return;
    }
    ++tick;
    if (hurt > 0)
        --hurt;
    if (shock > 0)
        --shock;
    if (recoil > 0)
        --recoil;
    if (immune > 0)
        --immune;
    if (bannerTtl > 0)
        --bannerTtl;
    if (attract > 0)
        --attract;
    if (chainTtl > 0 && --chainTtl == 0)
        stats.chain = 0;
    if (visuals) {
        std::erase_if(fx, [this](auto& e) { return tick - e.start >= e.duration; });
        std::erase_if(toasts, [](auto& t) { return --t.ttl <= 0; });
    }
    if (finalAge >= 0) {
        ++finalAge;
        if (finalAge == deathTick - 5 * hz) {
            sfx(Sound::Alarm);
            notice("TERMINAL DIVE", "NO ESCAPE", 0xff527c, 134);
        }
        if (finalAge >= deathTick) {
            end(species[ender].name);
            return;
        }
    }
    encounter();
    // A timeout and a Crown kill both give the reaper its own clean first frame.
    if (finalAge == 0)
        return;
    movePilot(in);
    moveMobs();
    // Frame both combatants without hitching the camera to every dodge.
    Vec goal{};
    if (auto* major = boss()) {
        Vec delta = major->p - pos;
        goal.x = clamp(delta.x * .31f, -127.f, 127.f);
        goal.y = clamp(delta.y * .51f - 10.f, -151.f, 132.f);
    }
    framing = mix(framing, goal, .063f);
    indexMobs();
    assistCombat();
    fireWeapons();
    moveShots();
    moveHazards();
    processFallen();
    moveLoot();
    if (hp <= 0) {
        end(fate);
        return;
    }
    if (finalAge < 0)
        assistEncounter();
    if (page != Page::Combat || assist.phase == RescuePhase::Banner)
        return;
    if (!assist.practice && stats.xp >= required() && finalAge < 0) {
        stats.xp -= required();
        ++stats.level;
        prepareCards();
    }
}
} // namespace mf

namespace mf {
void Game::movePilot(Input in) {
    if (dashCD > 0)
        --dashCD;
    focus = in.focus;
    Vec direction = movement(in);
    if (dash == 13) {
        dashCD = dashTicks();
        immune = max(immune, 22);
        sfx(Sound::Dash);
        effect(Effect::Ring, pos, {}, 17, 59, 0x78ffff);
    }
    if (dash > 0) {
        vel = dashDir * (345 + dash * 17);
        if (dash % 2)
            effect(Effect::Trail, pos, vel, 18, float(runFrame()), pose == 0 && face < 0 ? 1 : 0);
        --dash;
    } else
        vel = direction.sq() > 0 ? mix(vel, direction * 171.f, .185f) : Vec{};
    pos += vel * step;
    stride += vel.len() * step * .082f;
    if (stride >= 8)
        stride -= 8;
    // A turn needs a clear vertical bias. Hysteresis avoids flickering
    // between atlases during small steering corrections on a diagonal.
    if (std::abs(vel.x) > 53)
        face = vel.x > 0 ? 1 : -1;
    float bias = std::abs(vel.y) - std::abs(vel.x);
    if (bias > 50)
        pose = vel.y > 0 ? 1 : 2;
    else if (bias < 2)
        pose = 0;
}
void Game::moveLoot() {
    for (auto& d : loot) {
        ++d.age;
        Vec off = pos - d.p;
        float r = off.sq();
        bool friendDrop = d.type == Item::Friend;
        float pull = friendDrop ? 79.f : float(magnetRange());
        if (r < sqr(pull) || (!friendDrop && attract > 0))
            d.magnet = true;
        if (d.magnet)
            d.v = mix(d.v, off.unit() * max(475.f, min(1100.f, off.len() * 4)), .23f);
        else
            d.v *= .93f;
        d.p += d.v * step;
        if (r < sqr(23)) {
            d.age = -1;
            if (d.type == Item::Crystal) {
                gainXP(d.count);
                if (tick % 3 == 0)
                    sfx(Sound::Pickup);
                effect(Effect::Ping, d.p, {}, 13, 8, d.count >= 4 ? 0xffba46 : 0x49fefe);
            } else if (d.type == Item::Med) {
                heal(16);
                sfx(Sound::Pickup);
                toast("Hull repair  +16", 0x6ffbad);
            } else if (d.type == Item::Shield) {
                shield = min(36, shield + 16);
                sfx(Sound::Pickup);
                toast("Shield cell  +16", 0x6bdbff);
            } else if (d.type == Item::Vacuum) {
                attract = hz * 4;
                effect(Effect::Ring, pos, {}, 48, 600, 0x52f8fe);
                toast("Crystal sweep", 0xffbc4b);
                sfx(Sound::Reward);
            } else {
                ++stats.saved;
                allyCount = min(3, allyCount + 1);
                int before = hp;
                heal(5);
                string repair = hp > before ? fmt("  +%d HP", hp - before) : "";
                gainXP(7);
                sfx(Sound::Rescue);
                effect(Effect::Ring, pos, {}, 30, 88, 0xffb11e);
                // A full escort still has a reason to return for each beacon.
                if (stats.saved % 5 == 0) {
                    flight = 0;
                    flightOrigin = pos + framing;
                    flightDir = Vec{stats.saved % 10 == 0 ? -1.f : 1.f, -.34f}.unit();
                    toast("Air support inbound!" + repair, 0xffcb55);
                } else
                    toast(fmt("Heat Seeker rescued!    %d/5", stats.saved % 5) + repair, 0xffcb55);
            }
        }
    }
    std::erase_if(loot, [this](auto& item) {
        return item.age < 0 || item.age > hz * 30 || (!item.magnet && (item.p - pos).sq() > sqr(1230));
    });
}
} // namespace mf
