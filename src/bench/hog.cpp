#include "bench/hog.h"

#include "common/error.h"

#include <sys/mman.h>
#include <unistd.h>

#include <thread>
#include <vector>

namespace unfreeze::bench {

namespace {

// xorshift64: a very fast pseudo-random generator. Good enough to stop zram
// from compressing our pages to nothing.
std::uint64_t next_random(std::uint64_t& state)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

unsigned char* allocate(std::size_t bytes)
{
    // MAP_NORESERVE: don't refuse the mapping up front just because it's
    // big. Memory is only really used when pages are first written.
    void* data = mmap(nullptr, bytes, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (data == MAP_FAILED) {
        throw_errno("cannot allocate hog memory");
    }
    return static_cast<unsigned char*>(data);
}

// Random bytes in the first third of each page, zeros in the rest. zram
// compresses that to about a third, close to what it gets on real heaps.
void fill(unsigned char* data, std::size_t bytes, std::size_t page, std::uint64_t& state)
{
    for (std::size_t offset = 0; offset < bytes; offset += page) {
        auto* words = reinterpret_cast<std::uint64_t*>(data + offset);
        for (std::size_t i = 0; i < page / 3 / sizeof(std::uint64_t); ++i) {
            words[i] = next_random(state);
        }
    }
}

void hog(std::size_t bytes, std::size_t page, std::uint64_t seed)
{
    unsigned char* data = allocate(bytes);
    std::uint64_t state = seed;
    fill(data, bytes, page, state);

    std::size_t pages = bytes / page;
    while (true) {
        data[(next_random(state) % pages) * page] ^= 1;
    }
}

} // namespace

void run_hog(const HogOptions& options)
{
    auto page = static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
    std::size_t per_thread = options.bytes / options.threads / page * page;

    std::vector<std::jthread> threads;
    for (unsigned i = 0; i < options.threads; ++i) {
        threads.emplace_back(hog, per_thread, page, 0x9E3779B97F4A7C15ULL + i);
    }
}

} // namespace unfreeze::bench
