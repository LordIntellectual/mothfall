// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "files.hpp"
#define DR_MP3_NO_STDIO
#define DR_MP3_IMPLEMENTATION
#include <dr_mp3.h>

namespace mf {
// Keep only the compressed file in memory. Decode one mixer block at a time.
class Song {
    vector<unsigned char> bytes;
    drmp3 stream{};
    bool ready = false;

  public:
    Song() = default;
    Song(const Song&) = delete;
    Song& operator=(const Song&) = delete;
    ~Song() {
        if (ready)
            drmp3_uninit(&stream);
    }
    bool open(const string& file) {
        bytes = readAsset(file);
        ready = !bytes.empty() && drmp3_init_memory(&stream, bytes.data(), bytes.size(), nullptr);
        return ready && stream.sampleRate == soundRate && stream.channels == 2;
    }
    bool rewind() { return drmp3_seek_to_pcm_frame(&stream, 0); }
    size_t read(Sint16* output, size_t frames) { return drmp3_read_pcm_frames_s16(&stream, frames, output); }
};
} // namespace mf
