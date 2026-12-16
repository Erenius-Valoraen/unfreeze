#include "common/cgroup.h"

#include "common/process.h"
#include "common/psi.h"
#include "common/text.h"
#include "common/unique_fd.h"
#include "common/vmstat.h"

#include <fcntl.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <sstream>

namespace unfreeze {

std::optional<Cgroup> Cgroup::of_unit(const std::string& unit)
{
    std::string path =
        capture({"systemctl", "--user", "show", "-p", "ControlGroup", "--value", unit});
    while (!path.empty() && (path.back() == '\n' || path.back() == ' ')) {
        path.pop_back();
    }
    if (path.empty()) {
        return std::nullopt;
    }
    return Cgroup("/sys/fs/cgroup" + path);
}

bool Cgroup::exists() const { return std::filesystem::exists(path_ + "/cgroup.procs"); }

std::string Cgroup::read(const char* file) const
{
    std::ifstream in(path_ + "/" + file);
    std::ostringstream contents;
    contents << in.rdbuf();
    return contents.str();
}

std::uint64_t Cgroup::memory_current() const
{
    return parse_leading_uint(read("memory.current")).value_or(0);
}

std::uint64_t Cgroup::memory_swap_current() const
{
    return parse_leading_uint(read("memory.swap.current")).value_or(0);
}

std::optional<std::uint64_t> Cgroup::memory_high() const
{
    return parse_leading_uint(read("memory.high"));
}

void Cgroup::set_memory_high(std::optional<std::uint64_t> bytes) const
{
    std::ofstream(path_ + "/memory.high") << (bytes ? std::to_string(*bytes) : "max");
}

std::uint64_t Cgroup::refaults() const
{
    std::string stat = read("memory.stat");
    return parse_vmstat(stat, "workingset_refault_anon") +
           parse_vmstat(stat, "workingset_refault_file");
}

Nanos Cgroup::system_cpu() const
{
    return static_cast<Nanos>(parse_vmstat(read("cpu.stat"), "system_usec")) * 1000;
}

Nanos Cgroup::memory_stall() const { return parse_stall(read("memory.pressure")).some; }

bool Cgroup::frozen() const
{
    // cgroup.events says whether the freeze has actually completed.
    return parse_vmstat(read("cgroup.events"), "frozen") == 1;
}

bool Cgroup::reclaim(std::uint64_t bytes, std::optional<int> swappiness) const
{
    UniqueFd fd(open((path_ + "/memory.reclaim").c_str(), O_WRONLY | O_CLOEXEC));
    if (!fd.valid()) {
        return false;
    }
    std::string request = std::to_string(bytes);
    if (swappiness) {
        request += " swappiness=" + std::to_string(*swappiness);
    }
    if (write(fd.get(), request.data(), request.size()) >= 0) {
        return true;
    }
    // Kernels before 6.11 don't know the swappiness argument.
    if (errno == EINVAL && swappiness) {
        return reclaim(bytes);
    }
    return false;
}

std::vector<std::string> Cgroup::children() const
{
    std::vector<std::string> names;
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(path_, error)) {
        if (entry.is_directory()) {
            names.push_back(entry.path().filename());
        }
    }
    return names;
}

} // namespace unfreeze
