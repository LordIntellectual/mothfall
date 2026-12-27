// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "types.hpp"
#include "paths.hpp"
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace mf {
// Use a separate file so atomic replacement of campaign.sav preserves the
// lock. A second instance can play in memory without reverting progress.
struct CampaignWriter {
#ifdef _WIN32
    HANDLE lock = INVALID_HANDLE_VALUE;
#else
    int fd = -1;
#endif
    CampaignWriter() = default;
    CampaignWriter(const CampaignWriter&) = delete;
    CampaignWriter& operator=(const CampaignWriter&) = delete;
    bool acquire(const string& dir, const string& path) {
        std::error_code error;
        std::filesystem::create_directories(nativePath(dir), error);
        if (error)
            return false;
#ifdef _WIN32
        auto file = nativePath(path + ".lock");
        lock = CreateFileW(file.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        return lock != INVALID_HANDLE_VALUE;
#else
        fd = ::open((path + ".lock").c_str(), O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
        return fd >= 0 && ::flock(fd, LOCK_EX | LOCK_NB) == 0;
#endif
    }
    ~CampaignWriter() {
#ifdef _WIN32
        if (lock != INVALID_HANDLE_VALUE)
            CloseHandle(lock);
#else
        if (fd >= 0)
            ::close(fd);
#endif
    }
};
} // namespace mf
