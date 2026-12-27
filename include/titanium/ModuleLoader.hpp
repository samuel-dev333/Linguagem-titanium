#pragma once

#include <filesystem>
#include <string>

namespace titanium {

class ModuleLoader {
public:
    static std::string loadSource(const std::filesystem::path& entryFile);
};

} // namespace titanium
