#include "common/signals.h"

#include <csignal>

namespace unfreeze {

void handle_signals(std::initializer_list<int> signals, void (*handler)(int))
{
    struct sigaction action{};
    action.sa_handler = handler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0; // deliberately no SA_RESTART, see the header

    for (int signal : signals) {
        sigaction(signal, &action, nullptr);
    }
}

} // namespace unfreeze
