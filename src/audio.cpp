// SPDX-License-Identifier: MPL-2.0
#include "audio.hpp"
#ifdef __ANDROID__
#include "device_mixer.hpp"
#endif
#include "sim.hpp"
#ifdef MOTHFALL_MUSIC
#if defined(_WIN32) || defined(__ANDROID__)
#include "music.hpp"
#else
#include <mpg123.h>
#endif
#endif

namespace mf {
// Short two-layer arcade voices. Generate once, then let the mixer reuse them.
// All noise and oscillators use a private seed and never advance game RNG.
Samples synth(Sound sound, int variant) {
    float seconds = .25f;
    switch (sound) {
        case Sound::AssistBanner:
            seconds = 1.97f;
            break;
        case Sound::JujuJump:
            seconds = .48f;
            break;
        case Sound::JujuSlam:
            seconds = .63f;
            break;
        case Sound::Launch:
            seconds = 1.08f;
            break;
        case Sound::Hit:
            seconds = .28f;
            break;
        case Sound::Pickup:
            seconds = .109f;
            break;
        case Sound::Level:
            seconds = .66f;
            break;
        case Sound::Rescue:
        case Sound::Reward:
            seconds = .73f;
            break;
        case Sound::Impact:
            seconds = .75f;
            break;
        case Sound::Alarm:
            seconds = 1.46f;
            break;
        case Sound::Death:
            seconds = 1.73f;
            break;
        case Sound::Flyby:
            seconds = 1.99f;
            break;
        case Sound::Tap:
            seconds = .087f;
            break;
        default:
            break;
    }
    int n = int(soundRate * seconds);
    Samples data(n * 2);
    Rng rng{u32(1349 + variant)};
    float noiseLo = 0, noiseMid = 0;
    auto sine = [](float x) { return std::sin(tau * x); };
    float pitch = variant ? 1.052f : 1.f;
    for (int i = 0; i < n; ++i) {
        float time = i / float(soundRate);
        float t = time * pitch, u = time / seconds, v = 1 - u;
        float raw = rng.range(-1, 1);
        noiseLo = mix(noiseLo, raw, .032f);
        noiseMid = mix(noiseMid, raw, .25f);
        float rumble = (noiseLo * 3.5f + .15f * noiseMid);
        float env = sat(i / 125.f) * sat(v * 13);
        auto chirp = [&](float a, float b) { return sine(t * (a + .5f * (b - a) * u)); };
        auto notes = [&](float freq, float beat, int count) {
            constexpr float scale[] = {1, 1.259921f, 1.498307f, 2, 2.519842f, 2.996614f, 4};
            float str = 0;
            for (int j = 0; j < count; ++j) {
                float tt = t - beat * j;
                if (tt < 0)
                    break;
                float phase = tt * freq * scale[j];
                str += (sine(phase) + .25f * sine(phase * 2.008f) + .11f * sine(phase * 3.0f)) *
                       sat(tt * 214) * std::exp(-tt * 7);
            }
            return str;
        };
        float s = 0;
        switch (sound) {
            case Sound::AssistBanner: {
                // Hit on rescue contact and let the sweep follow the artwork.
                env *= 1.f + .22f * std::exp(-sqr((time - .006f) * 170));
                float rush = .68f * std::exp(-sqr((time - .095f) * 8.f));
                s = (.7f * noiseMid + .5f * rumble + .24f * sine(t * (88 + 845 * t))) * rush;
                float phase = 57 * t + 3.8f * (1 - std::exp(-38 * t));
                float body = sine(phase) + .43f * sine(2.01f * phase) + .18f * sine(3 * phase);
                float clang = sine(411 * t) + .54f * sine(703 * t) + .31f * sine(1267 * t);
                s += sat(t * 490) * ((1.32f * body + .85f * rumble) * std::exp(-3.8f * t) +
                                    (.36f * clang + .26f * noiseMid) * std::exp(-2.6f * t) +
                                    1.6f * raw * std::exp(-44 * t));
                // A pair of receding reflections behind the central hit.
                for (float delay : {.19f, .38f}) {
                    float echo = t - delay;
                    if (echo > 0)
                        s += (.5f - delay) * sat(echo * 260) * std::exp(-5 * echo) *
                             (sine(113 * echo) + sine(410 * echo) + rumble);
                }
                break;
            }
            case Sound::JujuJump: {
                float air = sine(.5f * u);
                float lift = (150 + 465 * u * u) * t;
                s = (.48f * noiseMid + .24f * rumble) * air * v +
                    (.32f * sine(lift) + .11f * sine(2.01f * lift)) * air * v +
                    .6f * sine(t * (94 + 200 * t)) * std::exp(-22 * t);
                break;
            }
            case Sound::JujuSlam: {
                float thud = 54 * t + 2.8f * (1 - std::exp(-57 * t));
                float crack = (raw - noiseMid) * std::exp(-61 * t);
                float debris = (.38f + .22f * sine(24 * t)) * noiseMid * std::exp(-6 * t);
                s = 1.25f * crack + debris + .72f * rumble * v * v +
                    (.95f * sine(thud) + .46f * sine(2.06f * thud)) * std::exp(-8 * t);
                break;
            }
            case Sound::Launch:
                s = .42f * notes(164.8f, .093f, 7) + .38f * rumble * v + .17f * chirp(69, 158) * v;
                break;
            case Sound::Pistol: {
                // A compact report with a bright slide click between volleys.
                float crack = (raw - noiseMid) * std::exp(-92 * t);
                float body = sine(110 * t + 2.4f * (1 - std::exp(-85 * t)));
                float click = sine(1670 * t) * std::exp(-sqr((t - .042f) * 230));
                s = .78f * crack + (.32f * body + .53f * noiseMid) * std::exp(-35 * t) + .11f * click;
                break;
            }
            case Sound::Volley:
                s = .40f * noiseMid * v * v + .2f * chirp(435, 79) * v * v + .09f * rumble * v;
                break;
            case Sound::Ping:
                s = .21f * chirp(877, 280) * v * v * v;
                break;
            case Sound::Arc:
                s = .16f * noiseMid * v * (1 + sine(53 * t)) +
                    .097f * sine(277 * t + 1.34f * sine(93 * t)) * v;
                break;
            case Sound::Beam:
                s = .20f * chirp(755, 56) * v * v + .12f * chirp(1400, 230) * v * v;
                break;
            case Sound::Saw:
                s = .17f * noiseMid * v + .12f * chirp(107, 321) * sine(45 * t) * v;
                break;
            case Sound::Burst:
                s = .38f * rumble * v * v + .15f * chirp(123, 23) * v * v + .13f * noiseMid * v;
                break;
            case Sound::Hit:
                s = (.55f * rumble + .32f * chirp(218, 37) + .24f * noiseMid) * v;
                break;
            case Sound::Pickup:
                s = .15f * chirp(967, 1491) * v * v;
                break;
            case Sound::Level:
                s = .41f * notes(329.63f, .069f, 6);
                break;
            case Sound::Select:
                s = .36f * notes(369.99f, .047f, 3);
                break;
            case Sound::Rescue:
                s = .30f * notes(246.94f, .091f, 5);
                break;
            case Sound::Lock:
                s = (.23f * sine(654 * t) + .16f * sine(1308 * t)) * sat(2.1f * sine(8 * t)) * v;
                break;
            case Sound::Impact:
                s = (.78f * rumble + .14f * noiseMid + .36f * chirp(107, 18)) * v * v;
                break;
            case Sound::Alarm:
                s = (.34f * sine(226 * t + 6.1f * sine(2.34f * t)) + .24f * sine(113 * t)) *
                    (.58f + .42f * sine(2.34f * t)) * sat(v * 3);
                break;
            case Sound::Death:
                s = (.46f * rumble + .46f * chirp(162, 19) + .18f * chirp(243, 35)) * v * v +
                    .28f * (sine(110 * t) + .6f * sine(164.81f * t)) * (1 - v) * v * 2;
                break;
            case Sound::Dash:
                s = (.29f * noiseMid + .20f * chirp(620, 87)) * sine(.5f * u);
                break;
            case Sound::Reward:
                s = .39f * notes(277.18f, .083f, 7);
                break;
            case Sound::Tap:
                s = .31f * chirp(520, 900) * v * v;
                break;
            case Sound::Flyby: {
                float fly = std::exp(-sqr(5 * (u - .45f)));
                s = (.37f * rumble + .44f * noiseMid + .092f * chirp(329, 65) + .041f * chirp(1187, 285)) *
                    fly;
                break;
            }
            case Sound::Count:
                break;
        }
        float amp = std::tanh(s) * env * 16384;
        float pan = sound == Sound::Flyby ? (variant ? 1.f : -1.f) * clamp(2.95f * (u - .45f), -1.f, 1.f)
                                          : (variant ? .09f : -.09f);
        if (sound == Sound::AssistBanner)
            pan = 0.f;
        data[2 * i] = Sint16(amp * (1 - max(0.f, pan) * .82f));
        data[2 * i + 1] = Sint16(amp * (1 + min(0.f, pan) * .82f));
    }
    return data;
}
int cooldown(Sound s) {
    switch (s) {
        case Sound::Pickup:
            return 11;
        case Sound::Burst:
            return 9;
        case Sound::Impact:
            return 18;
        case Sound::Volley:
        case Sound::Arc:
        case Sound::Saw:
        case Sound::Beam:
            return 12;
        case Sound::Alarm:
            return 70;
        default:
            return 5;
    }
}
Score scoreFor(const Game& game) {
    if (game.page != Page::Combat && game.page != Page::Choice)
        return Score::Menu;
    return game.boss() ? Score::Boss : Score::Play;
}

struct Mixer::Music {
    int current = -1;
#ifdef MOTHFALL_MUSIC
    // Slot zero loops in menus. Slots 1-3 rotate. Slot 4 temporarily takes over during a boss.
    static constexpr int bossSlot = 4;
    int combat = 1;
    float gain = 0;
    array<Sint16, 2> lastFrame{};
    static constexpr const char* files[] = {"menu.mp3", "combat-1.mp3", "combat-2.mp3", "combat-3.mp3",
                                            "boss.mp3"};
#if defined(_WIN32) || defined(__ANDROID__)
    array<std::unique_ptr<Song>, bossSlot + 1> songs{};
    explicit Music(const string& root) {
        for (int i = 0; i <= bossSlot; ++i) {
            auto decoder = std::make_unique<Song>();
            if (decoder->open(root + "/audio/" + files[i]))
                songs[i] = std::move(decoder);
        }
    }
#else
    array<mpg123_handle*, bossSlot + 1> songs{};
    bool init = false;
    static bool valid(mpg123_handle* decoder) {
        long rate = 0;
        int channels = 0, encoding = 0;
        return mpg123_getformat(decoder, &rate, &channels, &encoding) == MPG123_OK && rate == soundRate &&
               channels == 2 && encoding == MPG123_ENC_SIGNED_16;
    }
    explicit Music(const string& root) {
        init = mpg123_init() == MPG123_OK;
        if (!init)
            return;
        for (int i = 0; i <= bossSlot; ++i) {
            auto* decoder = mpg123_new(nullptr, nullptr);
            if (!decoder)
                continue;
            mpg123_param(decoder, MPG123_ADD_FLAGS, MPG123_FORCE_STEREO | MPG123_QUIET | MPG123_GAPLESS, 0);
            mpg123_param(decoder, MPG123_FORCE_RATE, soundRate, 0);
            mpg123_format_none(decoder);
            mpg123_format(decoder, soundRate, MPG123_STEREO, MPG123_ENC_SIGNED_16);
            if (mpg123_open(decoder, (root + "/audio/" + files[i]).c_str()) == MPG123_OK && valid(decoder)) {
                songs[i] = decoder;
            } else {
                if (i < 2)
                    std::fprintf(stderr, "Theme unavailable: %s\n", files[i]);
                mpg123_delete(decoder);
            }
        }
    }
    ~Music() {
        for (auto* decoder : songs)
            if (decoder)
                mpg123_delete(decoder);
        if (init)
            mpg123_exit();
    }
#endif
    int select(Score score) {
        if (score == Score::Menu)
            return songs[0] ? 0 : -1;
        if (score == Score::Boss && songs[bossSlot])
            return bossSlot;
        for (int i = 1; i < bossSlot; ++i) {
            if (songs[combat])
                return combat;
            combat = combat % (bossSlot - 1) + 1;
        }
        return -1;
    }
    void rewindSlot(int index) {
#if defined(_WIN32) || defined(__ANDROID__)
        if (index >= 0 && !songs[index]->rewind())
            songs[index].reset();
#else
        if (index >= 0 && mpg123_seek(songs[index], 0, SEEK_SET) != 0) {
            mpg123_delete(songs[index]);
            songs[index] = nullptr;
        }
#endif
    }
    void decode(AudioBlock& out, Score score) {
        int wanted = select(score);
        // Fade the outgoing cue for 1/10 second. Suspend combat during a boss so
        // the next wave resumes at the interrupted sample instead of replaying the hook.
        if (wanted != current && gain <= 0) {
            if (current == 0 || current == bossSlot || score == Score::Menu)
                rewindSlot(current);
            if (score == Score::Menu) {
                if (current == bossSlot && songs[combat])
                    rewindSlot(combat);
                combat = 1;
            }
            current = wanted;
        }
        bool leaving = current != wanted;
        const int before = current;
        // Do not loop forever on an empty or malformed replacement track.
        size_t offset = 0;
        for (int attempts = 0; attempts < 5 && current >= 0 && offset < sizeof(out); ++attempts) {
#if defined(_WIN32) || defined(__ANDROID__)
            constexpr size_t frameBytes = sizeof(Sint16) * 2;
            auto available = (sizeof(out) - offset) / frameBytes;
            size_t frames = songs[current]->read(out.data() + offset / sizeof(Sint16), available);
            offset += frames * frameBytes;
            if (frames == available)
                continue;
            rewindSlot(current);
#else
            auto* decoder = songs[current];
            size_t done = 0;
            int status = mpg123_read(decoder, reinterpret_cast<unsigned char*>(out.data()) + offset,
                                     sizeof(out) - offset, &done);
            offset += done;
            if (status == MPG123_OK && done)
                continue;
            if (status == MPG123_NEW_FORMAT && valid(decoder))
                continue;
            if (status == MPG123_DONE)
                rewindSlot(current);
            else {
                mpg123_delete(decoder);
                songs[current] = nullptr;
            }
#endif
            // A boss can arrive during the last block of a song. Resume at
            // the next slot if the outgoing track finished during the fade.
            if (current > 0 && current < bossSlot)
                combat = current % (bossSlot - 1) + 1;
            if (leaving) {
                if (!songs[current])
                    current = -1;
                gain = 0;
                break;
            }
            current = select(score);
        }
        // Each approved track ends on a block boundary. Ease the first 2 ms
        // of a different recording in from the last stereo sample without
        // dropping or adding frames. Leave same-track loops untouched.
        if (before != current && current >= 0) {
            constexpr int ramp = soundRate / 500;
            for (int j = 0; j < ramp; ++j)
                for (int c = 0; c < 2; ++c)
                    out[2 * j + c] = Sint16((lastFrame[c] * (ramp - j) + out[2 * j + c] * j) / ramp);
        }
        lastFrame = {out[out.size() - 2], out.back()};
        for (size_t i = 0; i < out.size(); i += 2) {
            if (current < 0)
                gain = 0;
            else
                gain = clamp(gain + (leaving ? -10.f : 200.f) / soundRate, 0.f, 1.f);
            out[i] = Sint16(out[i] * gain);
            out[i + 1] = Sint16(out[i + 1] * gain);
        }
    }
#else
    explicit Music(const string&) {}
    void decode(AudioBlock&, Score) {}
#endif
};
Mixer::Mixer(const string& root) : music(std::make_unique<Music>(root)) {
    for (int n = 0; n < soundCount; ++n)
        for (int k = 0; k < 2; ++k)
            waves[n][k] = synth(Sound(n), k);
}
Mixer::~Mixer() = default;
int Mixer::song() const {
    return music->current;
}
void Mixer::play(Sound sound, int frame) {
    int id = int(sound);
    if (ready[id] > frame)
        return;
    ready[id] = frame + cooldown(sound);
    // Reserve three voices so a crowded screen cannot swallow the rescue cues.
    if (sound == Sound::AssistBanner || sound == Sound::JujuJump || sound == Sound::JujuSlam) {
        size_t slot = sound == Sound::AssistBanner ? 0 : sound == Sound::JujuJump ? 1 : 2;
        variant ^= 1;
        voices[slot] = {&waves[id][variant], 0};
        return;
    }
    for (size_t i = reserved; i < voices.size(); ++i)
        if (!voices[i].sample) {
            variant ^= 1;
            voices[i] = {&waves[id][variant], 0};
            return;
        }
}
void Mixer::mixBlock(AudioBlock& out, int volume, bool muted, bool quiet, bool pause, Score score) {
    array<float, std::tuple_size_v<AudioBlock>> fx{};
    for (auto& voice : voices)
        if (voice.sample) {
            const auto& src = *voice.sample;
            size_t count = min(src.size() - voice.at, fx.size());
            for (size_t i = 0; i < count; ++i)
                fx[i] += src[i + voice.at];
            voice.at += count;
            if (voice.at == src.size())
                voice.sample = nullptr;
        }
    AudioBlock theme{};
    music->decode(theme, score);
    float destination = muted ? 0.f : clamp(volume, 0, 100) * .01f;
    float bed = quiet ? 0.f : (pause ? .124f : .316f);
    if (voices[0].sample) {
        float age = voices[0].at / (2.f * soundRate);
        bed *= .38f + .62f * smooth((age - .85f) / 1.1f);
    }
    // Interpolate gain at the sample rate to avoid pops when muting or pausing.
    for (size_t i = 0; i < out.size(); i += 2) {
        master += (destination - master) * .004f;
        track += (bed - track) * .002f;
        for (int c = 0; c < 2; ++c) {
            float sum = (theme[i + c] * track + fx[i + c] * .566f) * master / 32768;
            float a = std::abs(sum);
            if (a > .78f)
                sum = std::copysign(.78f + .21f * std::tanh((a - .78f) / .21f), sum);
            out[i + c] = Sint16(sum * 32767);
        }
    }
}
Audio::Audio(const string& root, bool disabled) {
    if (disabled)
        return;
    SDL_AudioSpec request{};
    request.freq = soundRate;
    request.format = AUDIO_S16SYS;
    request.channels = 2;
    request.samples = 512;
    int changes = 0;
#ifdef __ANDROID__
    mixer = std::make_unique<DeviceMixer>(root);
    request.callback = DeviceMixer::callback;
    request.userdata = mixer.get();
    changes = SDL_AUDIO_ALLOW_SAMPLES_CHANGE;
#endif
    SDL_AudioSpec obtained{};
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0 ||
        !(device = SDL_OpenAudioDevice(nullptr, 0, &request, &obtained, changes))) {
        mixer.reset();
        std::fprintf(stderr, "Audio unavailable. Continuing silently.\n");
        return;
    }
#ifndef __ANDROID__
    mixer = std::make_unique<Mixer>(root);
#endif
}
Audio::~Audio() {
    if (device)
        SDL_CloseAudioDevice(device);
}
void Audio::update(int volume, bool muted, bool quiet, bool pause, Score score) {
    if (!device)
        return;
#ifdef __ANDROID__
    mixer->update(volume, muted, quiet, pause, score);
    if (!started) {
        started = true;
        SDL_PauseAudioDevice(device, 0);
    }
#else
    auto queued = SDL_GetQueuedAudioSize(device);
    // Keep 50-67 ms buffered at either render cap, with bounded catch-up.
    for (int i = 0; i < 4 && queued < sizeof(AudioBlock) * 3; ++i) {
        AudioBlock output;
        mixer->mixBlock(output, volume, muted, quiet, pause, score);
        if (SDL_QueueAudio(device, output.data(), sizeof(output)) != 0) {
            std::fprintf(stderr, "Audio device lost. Continuing silently.\n");
            SDL_CloseAudioDevice(device);
            device = 0;
            mixer.reset();
            return;
        }
        queued += sizeof(output);
    }
    if (SDL_GetAudioDeviceStatus(device) == SDL_AUDIO_PAUSED)
        SDL_PauseAudioDevice(device, 0);
#endif
}
void Audio::play(Sound sound, int frame) {
    if (mixer)
        mixer->play(sound, frame);
}
} // namespace mf
