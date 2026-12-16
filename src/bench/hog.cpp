#include "bench/hog.h"

#include "common/error.h"
#include "common/psi.h"

#include <sys/mman.h>
#include <sys/prctl.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <thread>
#include <vector>

namespace unfreeze::bench {

namespace {

constexpr std::array pattern_names{"burst", "ramp", "plateau", "leak"};

constexpr Nanos grow_step = milliseconds(100);

// plateau stops growing while some task waited for memory more than this
// share of the time. 20% is well into "the desktop stutters" territory.
constexpr double plateau_stall_limit = 0.2;

// xorshift64: a very fast pseudo-random generator. Good enough to stop zram
// from compressing our pages to nothing.
std::uint64_t next_random(std::uint64_t& state)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

// The hog's memory: one big mapping, filled page by page from the start.
// Workers only touch pages below `filled`.
struct Region {
    unsigned char* data = nullptr;
    std::size_t page = 0;
    std::size_t pages = 0;
    std::atomic<std::size_t> filled{0};
    std::atomic<std::uint64_t> writes{0}; // work done by all workers
};

void map_region(Region& region, std::uint64_t bytes)
{
    region.page = static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
    region.pages = bytes / region.page;

    // MAP_NORESERVE: don't refuse the mapping up front just because it's
    // big. Memory is only really used when pages are first written.
    void* data = mmap(nullptr, region.pages * region.page, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (data == MAP_FAILED) {
        throw_errno("cannot allocate hog memory");
    }
    region.data = static_cast<unsigned char*>(data);
}

// Fills pages up to `end` with random bytes in the first third of each page
// and zeros in the rest. zram compresses that to about a third, close to
// what it gets on real heaps.
void fill_to(Region& region, std::size_t end, std::uint64_t& state)
{
    for (std::size_t p = region.filled; p < end; ++p) {
        auto* words = reinterpret_cast<std::uint64_t*>(region.data + p * region.page);
        for (std::size_t i = 0; i < region.page / 3 / sizeof(std::uint64_t); ++i) {
            words[i] = next_random(state);
        }
    }
    region.filled.store(end, std::memory_order_release);
}

// Keeps writing to random filled pages so they all stay in use, the way a
// build keeps working on its data. Each worker writes its own byte of the
// page, so workers never race on the same byte.
void churn(Region& region, unsigned worker)
{
    std::uint64_t state = 0x9E3779B97F4A7C15ULL + worker;
    std::size_t offset = worker * sizeof(std::uint64_t) % (region.page / 3);
    while (true) {
        std::size_t filled = region.filled.load(std::memory_order_acquire);
        if (filled == 0) {
            sleep_until(now() + milliseconds(10));
            continue;
        }
        // Count in batches so the shared counter doesn't slow the loop down.
        for (int i = 0; i < 4096; ++i) {
            region.data[(next_random(state) % filled) * region.page + offset] ^= 1;
        }
        region.writes.fetch_add(4096, std::memory_order_relaxed);
    }
}

// Writes the work counter to `path` four times a second. The hog is killed
// rather than asked to stop, so the file is always at most 250 ms behind.
void report_progress(const Region& region, const std::string& path)
{
    while (true) {
        sleep_until(now() + milliseconds(250));
        std::ofstream(path, std::ios::trunc)
            << region.writes.load(std::memory_order_relaxed) << '\n';
    }
}

// Share of the last `interval` in which some task waited for memory.
double memory_stall_share(Stall& before, Nanos interval)
{
    Stall after = read_pressure().memory;
    double share = static_cast<double>(after.some - before.some) / static_cast<double>(interval);
    before = after;
    return share;
}

void grow(Region& region, const HogOptions& options)
{
    std::uint64_t state = 0x2545F4914F6CDD1DULL;
    if (options.pattern == Pattern::burst || options.grow_time <= 0) {
        fill_to(region, region.pages, state);
        return;
    }

    auto steps = static_cast<std::size_t>(std::max<Nanos>(options.grow_time / grow_step, 1));
    std::size_t pages_per_step = std::max<std::size_t>(region.pages / steps, 1);
    Stall stall = read_pressure().memory;
    Nanos next = now();

    while (region.filled < region.pages) {
        next += grow_step;
        sleep_until(next);
        bool hold = options.pattern == Pattern::plateau &&
                    memory_stall_share(stall, grow_step) > plateau_stall_limit;
        if (!hold) {
            fill_to(region, std::min(region.pages, region.filled + pages_per_step), state);
        }
    }
}

} // namespace

std::optional<Pattern> parse_pattern(std::string_view name)
{
    for (std::size_t i = 0; i < pattern_names.size(); ++i) {
        if (name == pattern_names[i]) {
            return static_cast<Pattern>(i);
        }
    }
    return std::nullopt;
}

const char* pattern_name(Pattern pattern)
{
    return pattern_names[static_cast<std::size_t>(pattern)];
}

Nanos default_grow_time(Pattern pattern)
{
    switch (pattern) {
    case Pattern::burst:
        return 0;
    case Pattern::ramp:
    case Pattern::plateau:
        return seconds(15);
    case Pattern::leak:
        return seconds(30);
    }
    return 0;
}

void run_hog(const HogOptions& options)
{
    // Set before starting workers: new threads inherit the name.
    prctl(PR_SET_NAME, "ufz-hog");
    Region region;
    map_region(region, options.bytes);

    // A leak never looks at its old memory again, so it has no workers.
    std::vector<std::jthread> workers;
    if (options.pattern != Pattern::leak) {
        for (unsigned i = 0; i < options.threads; ++i) {
            workers.emplace_back(churn, std::ref(region), i);
        }
    }
    if (!options.progress_path.empty()) {
        workers.emplace_back(report_progress, std::cref(region), options.progress_path);
    }

    grow(region, options);
    while (true) {
        pause(); // wait to be killed
    }
}

} // namespace unfreeze::bench
