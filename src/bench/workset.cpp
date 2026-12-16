#include "bench/workset.h"

#include "common/error.h"
#include "common/unique_fd.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <filesystem>
#include <vector>

namespace unfreeze::bench {

Workset::Workset(const std::string& path) : page_size_(sysconf(_SC_PAGESIZE))
{
    UniqueFd fd(open(path.c_str(), O_RDONLY | O_CLOEXEC));
    if (!fd.valid()) {
        throw_errno("cannot open " + path);
    }
    struct stat info{};
    if (fstat(fd.get(), &info) < 0) {
        throw_errno("cannot stat " + path);
    }
    size_ = static_cast<std::size_t>(info.st_size);

    // MAP_SHARED maps the file's page cache pages directly. Nothing is read
    // yet: each page is loaded the first time we touch it (a page fault).
    void* data = mmap(nullptr, size_, PROT_READ, MAP_SHARED, fd.get(), 0);
    if (data == MAP_FAILED) {
        throw_errno("cannot map " + path);
    }
    data_ = static_cast<const volatile unsigned char*>(data);
}

Workset::~Workset() { munmap(const_cast<unsigned char*>(data_), size_); }

unsigned Workset::touch() const
{
    unsigned sum = 0;
    for (std::size_t offset = 0; offset < size_; offset += page_size_) {
        sum += data_[offset];
    }
    return sum;
}

void create_workset(const std::string& path, std::size_t bytes)
{
    std::error_code error;
    if (std::filesystem::file_size(path, error) == bytes) {
        return;
    }
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());

    UniqueFd fd(open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644));
    if (!fd.valid()) {
        throw_errno("cannot create " + path);
    }

    // Real data rather than a sparse file, so every page exists on disk and
    // has to be read back after it's evicted.
    std::vector<unsigned char> chunk(1 << 20);
    for (std::size_t i = 0; i < chunk.size(); ++i) {
        chunk[i] = static_cast<unsigned char>(i * 31 + 7);
    }
    for (std::size_t written = 0; written < bytes; written += chunk.size()) {
        if (write(fd.get(), chunk.data(), chunk.size()) < 0) {
            throw_errno("cannot write " + path);
        }
    }
    fsync(fd.get());
}

} // namespace unfreeze::bench
