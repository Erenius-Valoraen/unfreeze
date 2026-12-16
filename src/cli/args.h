#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace unfreeze::cli {

// Bad command-line usage. main() prints it with a pointer to `unfreeze help`.
struct UsageError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Walks through command-line arguments one at a time.
class Args {
public:
    explicit Args(std::vector<std::string> args) : args_(std::move(args)) {}

    bool done() const { return pos_ >= args_.size(); }
    std::string next() { return args_.at(pos_++); }

    // The word after `flag`, e.g. "4G" in "--size 4G".
    std::string value(const std::string& flag);
    std::uint64_t number(const std::string& flag);

    // Everything not read yet, e.g. the command after "--".
    std::vector<std::string> rest();

private:
    std::vector<std::string> args_;
    std::size_t pos_ = 0;
};

} // namespace unfreeze::cli
