/*
 * SPDX-License-Identifier: MIT
 */

#include "grid_preferences.hpp"

#include "integer_parse_policy.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <utility>
#include <vector>

#if defined(__linux__)
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace launcher_ui::grid_preferences {
namespace {

#if defined(__linux__)
constexpr auto kFilename = "zero-grid-preferences.tsv";
constexpr size_t kMaxFileBytes = 256 * 1024;

std::filesystem::path directory()
{
#ifdef HAL_PLATFORM_SDL
    constexpr auto config_name = "applaunch-sdl";
    if (const char *override_dir = std::getenv("APPLAUNCH_SDL_CONFIG_DIR"))
        if (*override_dir) return override_dir;
#else
    constexpr auto config_name = "cardputerzero";
#endif
    if (const char *xdg = std::getenv("XDG_CONFIG_HOME"))
        if (*xdg) return std::filesystem::path(xdg) / config_name;
    if (const char *home = std::getenv("HOME"))
        if (*home) return std::filesystem::path(home) / ".config" / config_name;
    return {};
}

bool valid_key(const std::string &key)
{
    return !key.empty() && key.size() <= 300 &&
        key.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") ==
            std::string::npos;
}

Entries read(const std::filesystem::path &path)
{
    std::error_code error;
    if (std::filesystem::file_size(path, error) > kMaxFileBytes || error) return {};
    std::ifstream input(path);
    std::string line;
    if (!std::getline(input, line) || line != "zero-grid-v1") return {};

    Entries entries;
    while (std::getline(input, line)) {
        const auto first = line.find('\t');
        if (first == std::string::npos) continue;
        const auto second = line.find('\t', first + 1);
        if (second != first + 2 || (line[first + 1] != '0' && line[first + 1] != '1')) continue;
        const auto key = line.substr(0, first);
        unsigned launches = 0;
        if (!valid_key(key) || !integer_parse::complete(
                line.substr(second + 1), 0u, std::numeric_limits<unsigned>::max(), launches))
            continue;
        const bool favorite = line[first + 1] == '1';
        if (favorite || launches) entries.try_emplace(key, Entry{favorite, launches});
    }
    return entries;
}

bool write(const std::filesystem::path &path, const Entries &entries)
{
    std::ostringstream content;
    content << "zero-grid-v1\n";
    for (const auto &[key, entry] : entries)
        content << key << '\t' << (entry.favorite ? '1' : '0') << '\t' << entry.launches << '\n';
    const std::string text = content.str();
    if (text.size() > kMaxFileBytes) return false;

    const std::string pattern = path.string() + ".XXXXXX";
    std::vector<char> temporary(pattern.begin(), pattern.end());
    temporary.push_back('\0');
    const int fd = mkstemp(temporary.data());
    if (fd < 0) return false;

    FILE *stream = fdopen(fd, "w");
    bool okay = false;
    if (stream) {
        okay = std::fwrite(text.data(), 1, text.size(), stream) == text.size() &&
               std::fflush(stream) == 0 && fsync(fd) == 0;
        okay = std::fclose(stream) == 0 && okay;
    } else {
        close(fd);
    }
    if (okay && std::rename(temporary.data(), path.c_str()) == 0) return true;
    std::remove(temporary.data());
    return false;
}

struct FileLock
{
    int fd;
    ~FileLock() { if (fd >= 0) close(fd); }
};
#endif

} // namespace

Entries load()
{
#if defined(__linux__)
    const auto dir = directory();
    if (!dir.empty()) return read(dir / kFilename);
#endif
    return {};
}

bool update(Entries &current, const std::string &key, Change change)
{
#if defined(__linux__)
    if (!valid_key(key)) return false;
    const auto dir = directory();
    if (dir.empty()) return false;
    std::error_code error;
    std::filesystem::create_directories(dir, error);
    if (error) return false;

    const auto path = dir / kFilename;
    const auto lockfile = path.string() + ".lock";
    const FileLock lock{open(lockfile.c_str(), O_CREAT | O_CLOEXEC | O_NOFOLLOW | O_RDWR, 0600)};
    if (lock.fd < 0 || flock(lock.fd, LOCK_EX) != 0) return false;

    auto entries = read(path);
    auto &entry = entries[key];
    if (change == Change::ToggleFavorite) {
        entry.favorite = !entry.favorite;
    } else if (entry.launches != std::numeric_limits<unsigned>::max()) {
        ++entry.launches;
    }
    if (!entry.favorite && !entry.launches) entries.erase(key);
    if (!write(path, entries)) return false;
    current = std::move(entries);
    return true;
#else
    (void)current;
    (void)key;
    (void)change;
    return false;
#endif
}

} // namespace launcher_ui::grid_preferences
