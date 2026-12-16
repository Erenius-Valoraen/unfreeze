#include "cli/args.h"

#include "common/text.h"

namespace unfreeze::cli {

std::string Args::value(const std::string& flag)
{
    if (done()) {
        throw UsageError(flag + " needs a value");
    }
    return next();
}

std::uint64_t Args::number(const std::string& flag)
{
    std::string text = value(flag);
    auto parsed = parse_uint(text);
    if (!parsed) {
        throw UsageError(flag + " expects a whole number, got '" + text + "'");
    }
    return *parsed;
}

std::vector<std::string> Args::rest()
{
    std::vector<std::string> remaining(args_.begin() + static_cast<long>(pos_), args_.end());
    pos_ = args_.size();
    return remaining;
}

} // namespace unfreeze::cli
