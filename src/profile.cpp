// SPDX-License-Identifier: MPL-2.0
#include "paths.hpp"
#include "preferences.hpp"
#include "types.hpp"
#ifdef __ANDROID__
#include <SDL_system.h>
#endif
#include <cstdlib>
#include <fstream>
#include <sstream>
#ifdef _WIN32
#include "profile_io.hpp"
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace mf {
const array<Milestone, 10> research = {{
    {5, Beacon, "Heat Seeker HQ", "Unlocks the audience drone bay."},
    {32, -1, "Rescue relay", "Start with one Heat Seeker wingmate."},
    {65, Vortex, "Event horizon", "Unlocks the gravity cannon."},
    {105, -1, "Carbon plating", "Add 20 hull points to every run."},
    {150, Hive, "Vespid lab", "Unlocks the swarm launcher."},
    {210, -1, "Long antenna", "Pull in crystals from farther away."},
    {275, Flare, "Dawn engine", "Unlocks the orbital solar lance."},
    {350, -1, "Afterburner", "Dash recovers half a second sooner."},
    {450, -1, "Red alert", "Deploy with a 25-point energy shield."},
    {575, -1, "Siege command", "Start with a second random weapon."},
}};
string defaultDir() {
#ifdef __ANDROID__
    const char* dir = SDL_AndroidGetInternalStoragePath();
    return dir ? string(dir) + "/" + campaignName : string();
#elif defined(_WIN32)
    auto base = localData();
    return base.empty() ? string() : base + "/" + campaignName;
#else
    auto dir = std::getenv("XDG_DATA_HOME");
    if (dir && dir[0] == '/')
        return string(dir) + "/" + string(campaignName);
    auto home = std::getenv("HOME");
    if (home && home[0] == '/')
        return string(home) + "/.local/share/" + string(campaignName);
    return "." + string(campaignName);
#endif
}
namespace {
string encode(const Profile& p) {
    std::ostringstream s;
    s << "MF1 " << p.runs << " " << p.best << " " << p.bestTime << " " << p.marks << " " << p.crowns << " "
      << p.kills << " " << p.saved << " " << p.discovered;
    for (int v : p.mastery)
        s << " " << v;
    if (p.assists)
        s << " A1 " << p.assists;
    return s.str() + "\n";
}
bool parse(const string& path, Profile& target) {
    std::ifstream file(nativePath(path), std::ios::binary);
    if (!file)
        return false;
    char buf[1024]{};
    file.read(buf, sizeof buf);
    if (!file.eof() || file.bad())
        return false;
    string line(buf, size_t(file.gcount()));
    std::istringstream s(line);
    Profile p;
    string tag;
    if (!(s >> tag >> p.runs >> p.best >> p.bestTime >> p.marks >> p.crowns >> p.kills >> p.saved >>
          p.discovered) ||
        tag != "MF1")
        return false;
    for (int& v : p.mastery)
        if (!(s >> v) || v < 0 || v > 100000)
            return false;
    if (s >> tag && (tag != "A1" || !(s >> p.assists)))
        return false;
    if (p.runs < 0 || p.runs > 100000000 || p.best < 0 || p.bestTime < 0 || p.bestTime > 2160 ||
        p.marks < 0 || p.marks > 2000000000 || p.crowns < 0 || p.crowns > p.runs ||
        p.discovered >= (1u << enemyKinds) || encode(p) != line)
        return false;
    target = p;
    return true;
}
bool atomicWrite(const string& path, const string& data) {
#ifdef _WIN32
    return replaceSave(path, data);
#else
    string temp = path + ".tmp.XXXXXX";
    int fd = mkstemp(temp.data());
    if (fd < 0)
        return false;
    bool ok = ::write(fd, data.data(), data.size()) == ssize_t(data.size()) && ::fsync(fd) == 0;
    if (::close(fd) < 0)
        ok = false;
    if (ok && ::rename(temp.c_str(), path.c_str()) == 0)
        return true;
    ::unlink(temp.c_str());
    return false;
#endif
}
} // namespace
bool loadProfile(const string& path, Profile& p) {
    return parse(path, p) || parse(path + ".bak", p);
}
bool saveProfile(const string& path, const Profile& p) {
    auto dir = nativePath(path).parent_path();
    std::error_code err;
    if (!dir.empty())
        std::filesystem::create_directories(dir, err);
    if (err)
        return false;
    Profile prev;
    if (parse(path, prev) && !atomicWrite(path + ".bak", encode(prev)))
        return false;
    if (!atomicWrite(path, encode(p)))
        return false;
#ifndef _WIN32
    int dfd = ::open(dir.empty() ? "." : dir.c_str(), O_RDONLY | O_DIRECTORY);
    if (dfd >= 0) {
        ::fsync(dfd);
        ::close(dfd);
    }
#endif
    return true;
}
} // namespace mf
