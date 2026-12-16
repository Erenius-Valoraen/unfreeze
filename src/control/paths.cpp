#include "control/paths.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace unfreeze::control {

std::string runtime_dir()
{
    const char* base = std::getenv("XDG_RUNTIME_DIR");
    std::string dir = std::string(base ? base : "/tmp") + "/unfreeze";
    std::filesystem::create_directories(dir + "/held");
    return dir;
}

std::string events_path() { return runtime_dir() + "/events.log"; }

std::string daemon_lock_path() { return runtime_dir() + "/daemon.lock"; }

bool is_held(const std::string& unit)
{
    return std::filesystem::exists(runtime_dir() + "/held/" + unit);
}

void set_held(const std::string& unit, bool held)
{
    std::string marker = runtime_dir() + "/held/" + unit;
    if (held) {
        std::ofstream{marker};
    } else {
        std::filesystem::remove(marker);
    }
}

} // namespace unfreeze::control
