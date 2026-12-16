#include "tui/history.h"

#include <algorithm>

namespace unfreeze::tui {

void History::push(double value)
{
    values_.push_back(value);
    if (values_.size() > capacity_) {
        values_.pop_front();
    }
}

double History::max() const
{
    return values_.empty() ? 0 : *std::max_element(values_.begin(), values_.end());
}

std::vector<int> History::columns(int width, int height, double top) const
{
    std::vector<int> out(static_cast<std::size_t>(std::max(width, 0)), 0);
    if (top <= 0 || values_.empty()) {
        return out;
    }
    // Right-align: the last value lands in the last column.
    int offset = width - static_cast<int>(values_.size());
    for (std::size_t i = 0; i < values_.size(); ++i) {
        int column = offset + static_cast<int>(i);
        if (column < 0) {
            continue;
        }
        double scaled = values_[i] / top * height;
        out[static_cast<std::size_t>(column)] =
            std::clamp(static_cast<int>(scaled + 0.5), 0, height);
    }
    return out;
}

} // namespace unfreeze::tui
