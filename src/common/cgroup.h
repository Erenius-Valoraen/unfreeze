#pragma once

#include "common/clock.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace unfreeze {

// One cgroup v2 directory, and the few files unfreeze reads and writes.
// Reads return 0 or empty if the cgroup has gone away in the meantime.
class Cgroup {
public:
    explicit Cgroup(std::string path) : path_(std::move(path)) {}

    // The cgroup of a unit in the user's systemd instance, if it's running.
    static std::optional<Cgroup> of_unit(const std::string& unit);

    const std::string& path() const { return path_; }
    bool exists() const;

    std::uint64_t memory_current() const;
    std::uint64_t memory_swap_current() const;
    std::optional<std::uint64_t> memory_high() const; // nothing means "max"
    void set_memory_high(std::optional<std::uint64_t> bytes) const;

    // Pages brought back in after being evicted, anonymous and file.
    std::uint64_t refaults() const;
    // Time tasks in this cgroup spent running kernel code.
    Nanos system_cpu() const;
    // Total "some" memory stall time (PSI). See docs: it misses a lot.
    Nanos memory_stall() const;

    bool frozen() const;
    // Asks the kernel to push up to `bytes` of this cgroup's memory out to
    // swap or drop it. `swappiness` 200 means "swap anonymous memory only",
    // which a low system swappiness would otherwise avoid. Returns false if
    // it got less than asked.
    bool reclaim(std::uint64_t bytes, std::optional<int> swappiness = std::nullopt) const;

    // Names of child cgroups, e.g. the scopes inside a slice.
    std::vector<std::string> children() const;

private:
    std::string read(const char* file) const;

    std::string path_;
};

} // namespace unfreeze
