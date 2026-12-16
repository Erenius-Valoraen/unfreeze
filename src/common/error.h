#pragma once

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>

namespace unfreeze {

// Throws a runtime_error saying what failed and why, using the current errno.
[[noreturn]] inline void throw_errno(const std::string& what)
{
    throw std::runtime_error(what + ": " + std::strerror(errno));
}

} // namespace unfreeze
