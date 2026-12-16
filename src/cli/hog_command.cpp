#include "bench/hog.h"
#include "cli/commands.h"
#include "common/size.h"

namespace unfreeze::cli {

bench::Pattern pattern_value(Args& args, const std::string& flag)
{
    std::string name = args.value(flag);
    if (auto pattern = bench::parse_pattern(name)) {
        return *pattern;
    }
    throw UsageError("unknown pattern '" + name + "', expected burst, ramp, plateau or leak");
}

int hog_command(Args& args)
{
    bench::HogOptions options;
    while (!args.done()) {
        std::string flag = args.next();
        if (flag == "--size") {
            options.bytes = parse_size(args.value(flag));
        } else if (flag == "--pattern") {
            options.pattern = pattern_value(args, flag);
        } else if (flag == "--grow") {
            options.grow_time = seconds(static_cast<std::int64_t>(args.number(flag)));
        } else if (flag == "--progress") {
            options.progress_path = args.value(flag);
        } else if (flag == "--threads") {
            options.threads = static_cast<unsigned>(args.number(flag));
        } else {
            throw UsageError("unknown option for hog: " + flag);
        }
    }
    if (options.bytes == 0 || options.threads == 0) {
        throw UsageError("hog needs --size, and at least one thread");
    }
    bench::run_hog(options);
    return 0;
}

} // namespace unfreeze::cli
