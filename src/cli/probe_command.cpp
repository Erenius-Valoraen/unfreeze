#include "bench/probe.h"
#include "cli/commands.h"

namespace unfreeze::cli {

int probe_command(Args& args)
{
    bench::ProbeOptions options;
    while (!args.done()) {
        std::string flag = args.next();
        if (flag == "--workset") {
            options.workset_path = args.value(flag);
        } else if (flag == "--out") {
            options.out_path = args.value(flag);
        } else if (flag == "--period-ms") {
            options.period = milliseconds(static_cast<std::int64_t>(args.number(flag)));
        } else {
            throw UsageError("unknown option for probe: " + flag);
        }
    }
    if (options.workset_path.empty() || options.out_path.empty()) {
        throw UsageError("probe needs --workset and --out");
    }
    bench::run_probe(options);
    return 0;
}

} // namespace unfreeze::cli
