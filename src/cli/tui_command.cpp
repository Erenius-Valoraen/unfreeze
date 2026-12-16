#include "cli/commands.h"
#include "tui/app.h"

namespace unfreeze::cli {

int tui_command(Args& args)
{
    if (!args.done()) {
        throw UsageError("tui takes no options");
    }
    return tui::run_dashboard();
}

} // namespace unfreeze::cli
