// SPDX-License-Identifier: MPL-2.0
#include "campaign.hpp"
#include <fstream>
#include <stdexcept>

using namespace mf;
namespace fs = std::filesystem;

void check(bool success, const char* name) {
    if (!success)
        throw std::runtime_error(name);
}

int main(int argc, char** argv) {
    if (argc == 2 && string_view(argv[1]) == "--hold") {
        HANDLE file = CreateFileW(L"assets\\art\\swarm.png", GENERIC_READ, FILE_SHARE_READ, nullptr,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return 1;
        std::puts("locked");
        std::fflush(stdout);
        std::getchar();
        CloseHandle(file);
        return 0;
    }
    try {
        check(defaultDir().ends_with("/mothfall-player"), "unknown save folder");
        auto root = fs::temp_directory_path() / u8"Mothfall test \u6708 \u00e9";
        root += std::to_wstring(GetCurrentProcessId());
        check(fs::create_directory(root), "test directory");
        auto bytes = root.u8string();
        string dir(bytes.begin(), bytes.end());
        string path = dir + "/campaign.sav";
        Profile before{}, after{};
        before.runs = 2;
        before.marks = 75;
        {
            CampaignWriter writer;
            check(writer.acquire(dir, path), "first writer");
            CampaignWriter extra;
            check(!extra.acquire(dir, path), "second writer");
            check(saveProfile(path, before) && loadProfile(path, after), "round trip");
            check(after.runs == 2 && after.marks == 75, "saved values");
            before.runs = 3;
            check(saveProfile(path, before) && loadProfile(path, after) && after.runs == 3, "replacement");
            {
                std::ofstream damaged(nativePath(path), std::ios::binary);
                damaged << "incomplete";
            }
            check(loadProfile(path, after) && after.runs == 2, "backup recovery");
            check(saveProfile(path, before) && loadProfile(path, after) && after.runs == 3, "repair");
        }
        {
            CampaignWriter next;
            check(next.acquire(dir, path), "released lock");
        }
        check(fs::remove(root / "campaign.sav"), "remove save");
        check(fs::remove(root / "campaign.sav.lock"), "remove lock");
        check(fs::remove(root / "campaign.sav.bak"), "remove backup");
        check(fs::remove(root), "no orphaned files");
        std::puts("Unicode path, replacement, backup recovery and writer checks passed.");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Save check failed. %s\n", e.what());
        return 1;
    }
}
