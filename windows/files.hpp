// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "paths.hpp"
#include "types.hpp"
#ifdef __ANDROID__
#include <SDL.h>
#else
#include <fstream>
#endif

namespace mf {
inline vector<unsigned char> readAsset(const string& file) {
#ifdef __ANDROID__
    // SDL opens packaged resources through Android's asset manager.
    auto* stream = SDL_RWFromFile(file.c_str(), "rb");
    if (!stream)
        return {};
    const auto size = SDL_RWsize(stream);
    vector<unsigned char> bytes;
    if (size > 0 && size <= 64 * 1024 * 1024) {
        bytes.resize(size_t(size));
        if (SDL_RWread(stream, bytes.data(), 1, bytes.size()) != bytes.size())
            bytes.clear();
    }
    SDL_RWclose(stream);
#else
    // Asset paths use UTF-8, including when a profile folder is outside the system code page.
    std::ifstream stream(nativePath(file), std::ios::binary | std::ios::ate);
    auto size = stream.tellg();
    if (size <= 0 || size > 64 * 1024 * 1024)
        return {};
    vector<unsigned char> bytes(static_cast<size_t>(size));
    stream.seekg(0);
    if (!stream.read(reinterpret_cast<char*>(bytes.data()), size))
        return {};
#endif
    return bytes;
}
} // namespace mf
