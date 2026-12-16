#include "control/daemon.h"

#include "common/process.h"
#include "common/unique_fd.h"
#include "control/paths.h"

#include <fcntl.h>
#include <sys/file.h>

#include <stdexcept>

namespace unfreeze::control {

bool daemon_running()
{
    UniqueFd lock(open(daemon_lock_path().c_str(), O_RDONLY | O_CREAT | O_CLOEXEC, 0600));
    // If we can take the lock, nobody holds it.
    return lock.valid() && flock(lock.get(), LOCK_SH | LOCK_NB) < 0 && errno == EWOULDBLOCK;
}

void start_daemon(const std::string& self)
{
    wait_for(spawn({"systemd-run", "--user", "--quiet", "--collect", "--unit", daemon_unit,
                    "--slice=session.slice", "--property=MemoryMin=64M", "--", self, "daemon"}));
}

Cgroup jobs_slice_cgroup()
{
    wait_for(spawn({"systemctl", "--user", "start", jobs_slice}));
    auto cgroup = Cgroup::of_unit(jobs_slice);
    if (!cgroup) {
        throw std::runtime_error(std::string("cannot find the cgroup of ") + jobs_slice);
    }
    return *cgroup;
}

std::vector<std::string> job_units()
{
    std::vector<std::string> units;
    for (const auto& name : jobs_slice_cgroup().children()) {
        if (name.ends_with(".scope") || name.ends_with(".service")) {
            units.push_back(name);
        }
    }
    return units;
}

std::optional<std::string> find_job(const std::string& name)
{
    std::optional<std::string> match;
    for (const auto& unit : job_units()) {
        if (unit == name) {
            return unit;
        }
        if (unit.find(name) != std::string::npos) {
            if (match) {
                throw std::runtime_error("'" + name + "' matches more than one job");
            }
            match = unit;
        }
    }
    return match;
}

} // namespace unfreeze::control
