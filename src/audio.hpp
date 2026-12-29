// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "types.hpp"
#include <SDL.h>
#include <memory>

namespace mf {
using Samples = vector<Sint16>;
constexpr int soundCount = int(Sound::Count), soundRate = 48000;
static_assert(soundRate % hz == 0);
using AudioBlock = array<Sint16, 2 * soundRate / hz>;
Samples synth(Sound sound, int variant = 0);
int cooldown(Sound sound);

enum class Score { Menu, Play, Boss };
struct Game;
Score scoreFor(const Game& game);

// One stereo block per game tick. The same bus feeds the device and the
// offline renderer. No audio callback ever owns or locks game state.
class Mixer {
    struct Music;
    std::unique_ptr<Music> music;
    struct Voice {
        const Samples* sample = nullptr;
        size_t at = 0;
    };
    static constexpr size_t reserved = 3;
    array<Voice, 32 + reserved> voices{};
    array<array<Samples, 2>, soundCount> waves;
    array<int, soundCount> ready{};
    int variant = 0;
    float master = 0, track = 0;

  public:
    explicit Mixer(const string& root);
    ~Mixer();
    void play(Sound s, int frame);
    void mixBlock(AudioBlock& out, int volume, bool muted, bool quiet, bool pause, Score score = Score::Menu);
    int song() const;
};
class DeviceMixer;
struct Audio {
    SDL_AudioDeviceID device = 0;
#ifdef __ANDROID__
    std::unique_ptr<DeviceMixer> mixer;
    bool started = false;
#else
    std::unique_ptr<Mixer> mixer;
#endif
    Audio(const string& assets, bool disabled);
    ~Audio();
    void play(Sound s, int frame);
    void update(int volume, bool muted, bool quiet, bool pause, Score score = Score::Menu);
};
} // namespace mf
