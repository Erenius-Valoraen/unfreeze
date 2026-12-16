#include "bench/run.h"
#include "cli/commands.h"
#include "common/meminfo.h"
#include "common/size.h"

#include <optional>

namespace unfreeze::cli {

namespace {

// Enough to use up what's available and then a quarter of RAM more, so the
// kernel has to start reclaiming no matter how busy the machine already is.
std::uint64_t default_hog_size()
{
    MemInfo memory = read_meminfo();
    return memory.available + memory.total / 4;
}

std::uint64_t size_value(Args& args, const std::string& flag)
{
    try {
        return parse_size(args.value(flag));
    } catch (const std::invalid_argument& error) {
        throw UsageError(error.what());
    }
}

} // namespace

int bench_command(Args& args)
{
    bench::BenchOptions options;
    std::optional<Nanos> grow_time;
    while (!args.done()) {
        std::string flag = args.next();
        if (flag == "--size") {
            options.hog_bytes = size_value(args, flag);
        } else if (flag == "--pattern") {
            options.pattern = pattern_value(args, flag);
        } else if (flag == "--grow") {
            grow_time = seconds(static_cast<std::int64_t>(args.number(flag)));
        } else if (flag == "--baseline") {
            options.baseline = seconds(static_cast<std::int64_t>(args.number(flag)));
        } else if (flag == "--limit") {
            options.limit = seconds(static_cast<std::int64_t>(args.number(flag)));
        } else if (flag == "--recovery") {
            options.recovery = seconds(static_cast<std::int64_t>(args.number(flag)));
        } else if (flag == "--slice") {
            options.probe_slice = args.value(flag);
        } else if (flag == "--load-slice") {
            options.load_slice = args.value(flag);
        } else if (flag == "--json") {
            options.json_path = args.value(flag);
        } else if (flag == "--contain") {
            options.contain = true;
        } else if (flag == "--yes") {
            options.skip_countdown = true;
        } else if (flag == "--") {
            options.command = args.rest();
        } else {
            throw UsageError("unknown option for bench: " + flag);
        }
    }
    if (options.hog_bytes == 0) {
        options.hog_bytes = default_hog_size();
    }
    options.grow_time = grow_time.value_or(bench::default_grow_time(options.pattern));
    return bench::run_bench(options);
}

} // namespace unfreeze::cli
