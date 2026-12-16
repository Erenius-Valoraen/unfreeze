#include "common/file.h"

#include "common/error.h"

#include <fstream>
#include <sstream>

namespace unfreeze {

std::string read_file(const std::string& path)
{
    std::ifstream file(path);
    if (!file) {
        throw_errno("cannot read " + path);
    }
    std::ostringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

} // namespace unfreeze
