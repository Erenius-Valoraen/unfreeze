#include "bench/report.h"

#include "common/error.h"
#include "common/size.h"

#include <cstdio>
#include <format>
#include <fstream>
#include <functional>

namespace unfreeze::bench {

namespace {

using Cell = std::function<std::string(const PhaseStats&)>;

void print_row(const BenchResult& result, const char* label, const Cell& cell)
{
    std::string line = std::format("  {:<26}", label);
    for (const auto& phase : result.phases) {
        line += std::format("{:>12}", cell(phase));
    }
    std::puts(line.c_str());
}

std::string ms(double value) { return std::format("{:.1f}", value); }
std::string secs(Nanos value) { return std::format("{:.1f}", to_seconds(value)); }

// JSON strings here are things like kernel versions and command lines, so
// escaping quotes and backslashes is all we need.
std::string quoted(const std::string& text)
{
    std::string out = "\"";
    for (char c : text) {
        if (c == '"' || c == '\\') {
            out += '\\';
        }
        out += c;
    }
    return out + "\"";
}

std::string phase_json(const PhaseStats& p)
{
    return std::format(
        R"({{"name": {}, "seconds": {:.3f}, "frames": {}, "late_frames": {}, "hitches": {}, )"
        R"("freezes": {}, "median_ms": {:.3f}, "p99_ms": {:.3f}, "worst_ms": {:.3f}, )"
        R"("major_faults": {}, "memory_some_s": {:.3f}, "memory_full_s": {:.3f}, )"
        R"("cpu_some_s": {:.3f}, "io_some_s": {:.3f}, "oom_kills": {}}})",
        quoted(p.name), to_seconds(p.duration), p.frames, p.late_frames, p.hitches, p.freezes,
        p.median_ms, p.p99_ms, p.worst_ms, p.major_faults, to_seconds(p.stalls.memory.some),
        to_seconds(p.stalls.memory.full), to_seconds(p.stalls.cpu.some),
        to_seconds(p.stalls.io.some), p.oom_kills);
}

} // namespace

void print_report(const BenchResult& result)
{
    const auto& m = result.machine;
    std::printf("\nMachine: Linux %s, %u CPUs, %s RAM, %s swap\n", m.kernel.c_str(), m.cpus,
                format_size(m.memory).c_str(), format_size(m.swap).c_str());
    std::printf("Load:    %s, %s\n", result.load.c_str(), result.load_outcome.c_str());
    if (result.load_work > 0) {
        std::printf("Work:    %.1f million page writes\n",
                    static_cast<double>(result.load_work) / 1e6);
    }
    std::puts("");

    print_row(result, "", [](auto& p) { return p.name; });
    print_row(result, "seconds", [](auto& p) { return secs(p.duration); });
    print_row(result, "frames", [](auto& p) { return std::to_string(p.frames); });
    print_row(result, "late frames (> 16 ms)",
              [](auto& p) { return std::to_string(p.late_frames); });
    print_row(result, "hitches (> 100 ms)", [](auto& p) { return std::to_string(p.hitches); });
    print_row(result, "freezes (> 1 s)", [](auto& p) { return std::to_string(p.freezes); });
    print_row(result, "median frame (ms)", [](auto& p) { return ms(p.median_ms); });
    print_row(result, "p99 frame (ms)", [](auto& p) { return ms(p.p99_ms); });
    print_row(result, "worst frame (ms)", [](auto& p) { return ms(p.worst_ms); });
    print_row(result, "major page faults", [](auto& p) { return std::to_string(p.major_faults); });
    print_row(result, "memory stall, some (s)", [](auto& p) { return secs(p.stalls.memory.some); });
    print_row(result, "memory stall, full (s)", [](auto& p) { return secs(p.stalls.memory.full); });
    print_row(result, "io stall, some (s)", [](auto& p) { return secs(p.stalls.io.some); });
    print_row(result, "cpu stall, some (s)", [](auto& p) { return secs(p.stalls.cpu.some); });
    print_row(result, "kernel OOM kills", [](auto& p) { return std::to_string(p.oom_kills); });
}

void write_json(const std::string& path, const BenchResult& result)
{
    std::ofstream out(path);
    if (!out) {
        throw_errno("cannot write " + path);
    }
    const auto& m = result.machine;
    out << "{\n";
    out << std::format(R"(  "machine": {{"kernel": {}, "cpus": {}, "memory": {}, "swap": {}}},)",
                       quoted(m.kernel), m.cpus, m.memory, m.swap)
        << '\n';
    out << "  \"load\": " << quoted(result.load) << ",\n";
    out << "  \"load_outcome\": " << quoted(result.load_outcome) << ",\n";
    out << "  \"load_work\": " << result.load_work << ",\n";
    out << "  \"phases\": [\n";
    for (std::size_t i = 0; i < result.phases.size(); ++i) {
        out << "    " << phase_json(result.phases[i]);
        out << (i + 1 < result.phases.size() ? ",\n" : "\n");
    }
    out << "  ]\n}\n";
}

} // namespace unfreeze::bench
