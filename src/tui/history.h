#pragma once

#include <cstddef>
#include <deque>
#include <vector>

namespace unfreeze::tui {

// The last few minutes of one number, for the small graphs.
class History {
public:
    explicit History(std::size_t capacity = 180) : capacity_(capacity) {}

    void push(double value);
    double last() const { return values_.empty() ? 0 : values_.back(); }
    double max() const;

    // Column heights for an ftxui graph `width` wide and `height` tall, the
    // newest value on the right, scaled so `top` reaches the full height.
    std::vector<int> columns(int width, int height, double top) const;

private:
    std::deque<double> values_;
    std::size_t capacity_;
};

} // namespace unfreeze::tui
