// Minimal portable rt::fs root configuration for Linux tests before full file_system.cpp VFS port.
#include "file_system.h"

#include <mutex>

namespace rt::fs {
namespace {
std::mutex& mu() {
    static auto* m = new std::mutex;
    return *m;
}
std::filesystem::path& g_game() {
    static auto* p = new std::filesystem::path;
    return *p;
}
std::filesystem::path& g_overlay() {
    static auto* p = new std::filesystem::path;
    return *p;
}
}  // namespace

void configure(const std::filesystem::path& game, const std::filesystem::path& overlay) {
    std::lock_guard<std::mutex> lock(mu());
    g_game() = game;
    g_overlay() = overlay;
}

std::filesystem::path game_dir() {
    std::lock_guard<std::mutex> lock(mu());
    return g_game();
}

std::filesystem::path overlay_dir() {
    std::lock_guard<std::mutex> lock(mu());
    return g_overlay();
}

}  // namespace rt::fs
