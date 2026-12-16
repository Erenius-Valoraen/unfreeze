#include "bench/machine.h"

#include "common/meminfo.h"

#include <sys/utsname.h>

#include <thread>

namespace unfreeze::bench {

Machine describe_machine()
{
    utsname names{};
    uname(&names);
    MemInfo memory = read_meminfo();

    return {
        .kernel = names.release,
        .cpus = std::thread::hardware_concurrency(),
        .memory = memory.total,
        .swap = memory.swap_total,
    };
}

} // namespace unfreeze::bench
