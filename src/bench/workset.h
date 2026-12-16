#pragma once

#include <cstddef>
#include <string>

namespace unfreeze::bench {

// The probe's working set: a file mapped into memory and read every frame.
//
// File-backed pages are what the kernel evicts first under memory pressure,
// and a compositor's code, libraries and caches are exactly that kind of
// page. When they get evicted, every frame has to read them back from disk,
// and that's what a desktop freeze is.
class Workset {
public:
    explicit Workset(const std::string& path);
    ~Workset();

    Workset(const Workset&) = delete;
    Workset& operator=(const Workset&) = delete;

    // Reads one byte from every page. Returns a checksum so the compiler
    // can't skip the reads.
    unsigned touch() const;

private:
    const volatile unsigned char* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t page_size_ = 0;
};

// Creates the file behind a Workset, unless one of the right size exists.
void create_workset(const std::string& path, std::size_t bytes);

} // namespace unfreeze::bench
