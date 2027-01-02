#pragma once

#include <string>

namespace titanium {

class PackageBuilder {
public:
    static void createDeb(const std::string& binaryPath,
                          const std::string& outputPath,
                          const std::string& packageName,
                          const std::string& version,
                          const std::string& architecture);
    static void createAppImage(const std::string& binaryPath,
                               const std::string& outputPath,
                               const std::string& appName);
};

} // namespace titanium
