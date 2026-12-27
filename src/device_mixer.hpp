// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "audio.hpp"
#include <atomic>
#include <cstring>

namespace mf {
// The device thread owns the decoder, voice state and partial block. The game
// thread only publishes settings and sound cues, even during slow video frames.
class DeviceMixer {
    struct Settings {
        Uint8 volume, quiet, paused, score;
    };
    struct Cue {
        Sound sound;
        int frame;
    };
    static_assert(std::atomic<Settings>::is_always_lock_free);
    static_assert(std::atomic<unsigned>::is_always_lock_free);
    std::atomic<Settings> settings{Settings{0, 0, 0, Uint8(Score::Menu)}};
    array<Cue, 128> cues{};
    std::atomic<unsigned> read{0}, written{0};
    Mixer mixer;
    AudioBlock block{};
    size_t offset = sizeof(block);

    void refill() {
        unsigned first = read.load(std::memory_order_relaxed);
        const unsigned last = written.load(std::memory_order_acquire);
        while (first != last) {
            const auto& cue = cues[first++ % cues.size()];
            mixer.play(cue.sound, cue.frame);
        }
        read.store(first, std::memory_order_release);
        const auto s = settings.load(std::memory_order_relaxed);
        mixer.mixBlock(block, s.volume, false, s.quiet, s.paused, Score(s.score));
        offset = 0;
    }

  public:
    explicit DeviceMixer(const string& root) : mixer(root) {}
    void update(int volume, bool muted, bool quiet, bool paused, Score score) {
        settings.store({Uint8(muted ? 0 : clamp(volume, 0, 100)), Uint8(quiet), Uint8(paused), Uint8(score)},
                       std::memory_order_relaxed);
    }
    void play(Sound sound, int frame) {
        const unsigned next = written.load(std::memory_order_relaxed);
        // Drop an excess effect to keep both threads responsive during a burst.
        if (next - read.load(std::memory_order_acquire) >= cues.size())
            return;
        cues[next % cues.size()] = {sound, frame};
        written.store(next + 1, std::memory_order_release);
    }
    void fill(Uint8* out, size_t bytes) {
        // Android may request several 800-frame blocks plus a fraction of one.
        // Keep the remainder so consecutive callbacks reproduce each sample once.
        while (bytes) {
            if (offset == sizeof(block))
                refill();
            const auto n = min(bytes, sizeof(block) - offset);
            std::memcpy(out, reinterpret_cast<const Uint8*>(block.data()) + offset, n);
            offset += n;
            out += n;
            bytes -= n;
        }
    }
    static void SDLCALL callback(void* context, Uint8* out, int bytes) {
        if (bytes > 0)
            static_cast<DeviceMixer*>(context)->fill(out, size_t(bytes));
    }
};
} // namespace mf
