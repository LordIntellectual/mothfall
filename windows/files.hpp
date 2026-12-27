// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "paths.hpp"
#include "types.hpp"
#include <fstream>

namespace mf {
inline vector<unsigned char> readAsset(const string& file) {
    // Asset paths use UTF-8, including when a profile folder is outside the system code page.
    std::ifstream stream(nativePath(file), std::ios::binary | std::ios::ate);
    auto size = stream.tellg();
    if (size <= 0 || size > 64 * 1024 * 1024)
        return {};
    vector<unsigned char> bytes(static_cast<size_t>(size));
    stream.seekg(0);
    if (!stream.read(reinterpret_cast<char*>(bytes.data()), size))
        return {};
    return bytes;
}
} // namespace mf
