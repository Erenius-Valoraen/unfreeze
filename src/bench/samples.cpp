#include "bench/samples.h"

#include "common/error.h"

#include <charconv>
#include <fstream>
#include <stdexcept>

namespace unfreeze::bench {

namespace {

constexpr const char* header = "scheduled_ns,done_ns,major_faults";

// Parses one number from the front of `text` and moves past the comma after it.
template <typename T> T take_number(std::string_view& text)
{
    T value{};
    auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{}) {
        throw std::runtime_error("bad line in probe samples");
    }
    text.remove_prefix(static_cast<std::size_t>(end - text.data()));
    if (!text.empty() && text.front() == ',') {
        text.remove_prefix(1);
    }
    return value;
}

} // namespace

void write_frames(const std::string& path, const std::vector<Frame>& frames)
{
    std::ofstream out(path);
    if (!out) {
        throw_errno("cannot write " + path);
    }
    out << header << '\n';
    for (const auto& frame : frames) {
        out << frame.scheduled << ',' << frame.done << ',' << frame.major_faults << '\n';
    }
}

std::vector<Frame> read_frames(const std::string& path)
{
    std::ifstream in(path);
    if (!in) {
        throw_errno("cannot read probe samples " + path);
    }
    std::vector<Frame> frames;
    std::string line;
    std::getline(in, line); // header
    while (std::getline(in, line)) {
        std::string_view rest = line;
        Frame frame;
        frame.scheduled = take_number<Nanos>(rest);
        frame.done = take_number<Nanos>(rest);
        frame.major_faults = take_number<long>(rest);
        frames.push_back(frame);
    }
    return frames;
}

} // namespace unfreeze::bench
