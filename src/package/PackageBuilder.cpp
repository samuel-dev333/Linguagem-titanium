#include "titanium/PackageBuilder.hpp"

#include <llvm/ADT/SmallVector.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/Support/Program.h>
#include <llvm/Support/Error.h>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace titanium {
namespace {

std::string env(const char* name) {
    const char* value = std::getenv(name);
    return value ? value : "";
}

void run(const std::string& executable, const std::vector<std::string>& args) {
    auto resolved = llvm::sys::findProgramByName(executable);
    if (!resolved) {
        const std::string reason = llvm::toString(resolved.takeError());
        throw std::runtime_error("PackageBuilder: executável '" + executable +
            "' não encontrado no PATH (" + reason + ").");
    }

    const std::string program = *resolved;
    llvm::SmallVector<llvm::StringRef, 16> refs;
    refs.emplace_back(program);
    for (const auto& arg : args) refs.emplace_back(arg);

    std::string error;
    bool failed = false;
    const int code = llvm::sys::ExecuteAndWait(
        program, refs, std::nullopt, {}, 0, 0, &error, &failed);
    if (failed || code != 0) {
        throw std::runtime_error("PackageBuilder: " + program +
            " falhou (" + (error.empty() ? std::to_string(code) : error) + ")");
    }
}

std::filesystem::path tempRoot() {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    auto path = std::filesystem::temp_directory_path() /
        ("titanium-package-" + std::to_string(stamp));
    std::filesystem::create_directories(path);
    return path;
}

void requireFile(const std::filesystem::path& path, const char* message) {
    if (!std::filesystem::is_regular_file(path) ||
        std::filesystem::file_size(path) == 0) {
        throw std::runtime_error(message);
    }
}

void appendFile(std::ofstream& output, const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("PackageBuilder: não foi possível ler " + path.string());
    output << input.rdbuf();
    if (!output) throw std::runtime_error("PackageBuilder: falha ao anexar " + path.string());
}

} // namespace

void PackageBuilder::createDeb(const std::string& binaryPath,
                               const std::string& outputPath,
                               const std::string& packageName,
                               const std::string& version,
                               const std::string& architecture) {
    requireFile(binaryPath, "PackageBuilder: binário de entrada ausente.");
    const auto root = tempRoot();
    try {
        const auto control = root / "DEBIAN";
        const auto bin = root / "usr" / "bin";
        std::filesystem::create_directories(control);
        std::filesystem::create_directories(bin);
        std::filesystem::copy_file(binaryPath, bin / packageName,
            std::filesystem::copy_options::overwrite_existing);
        std::filesystem::permissions(bin / packageName,
            std::filesystem::perms::owner_all | std::filesystem::perms::group_read |
            std::filesystem::perms::group_exec | std::filesystem::perms::others_read |
            std::filesystem::perms::others_exec);

        std::ofstream metadata(control / "control");
        metadata << "Package: " << packageName << "\n"
                 << "Version: " << version << "\n"
                 << "Section: devel\nPriority: optional\n"
                 << "Architecture: " << architecture << "\n"
                 << "Maintainer: Titanium Project\n"
                 << "Description: Titanium compiler and toolchain\n";
        metadata.close();
        if (!metadata) throw std::runtime_error("PackageBuilder: falha ao gravar control.");

        const auto controlTar = root / "control.tar";
        const auto dataTar = root / "data.tar";
        run("tar", {"-C", control.string(), "-cf", controlTar.string(), "."});
        run("tar", {"-C", root.string(), "-cf", dataTar.string(), "usr"});
        run("zstd", {"-q", "-T0", "-3", "-f", controlTar.string(), "-o",
                     (root / "control.tar.zst").string()});
        run("zstd", {"-q", "-T0", "-3", "-f", dataTar.string(), "-o",
                     (root / "data.tar.zst").string()});
        std::ofstream(root / "debian-binary") << "2.0\n";
        run("ar", {"rcs", outputPath, (root / "debian-binary").string(),
                   (root / "control.tar.zst").string(), (root / "data.tar.zst").string()});
        requireFile(outputPath, "PackageBuilder: arquivo DEB não foi criado.");
        std::filesystem::remove_all(root);
    } catch (...) {
        std::error_code ignored;
        std::filesystem::remove_all(root, ignored);
        throw;
    }
}

void PackageBuilder::createAppImage(const std::string& binaryPath,
                                    const std::string& outputPath,
                                    const std::string& appName) {
    requireFile(binaryPath, "PackageBuilder: binário de entrada ausente.");
    const std::string runtime = env("TITANIUM_APPIMAGE_RUNTIME");
    if (runtime.empty()) {
        throw std::runtime_error(
            "AppImage requer TITANIUM_APPIMAGE_RUNTIME apontando para o runtime Type-2 "
            "oficial da arquitetura de destino.");
    }
    requireFile(runtime, "PackageBuilder: runtime AppImage não encontrado.");
    const auto root = tempRoot();
    try {
        const auto appDir = root / (appName + ".AppDir");
        const auto bin = appDir / "usr" / "bin";
        std::filesystem::create_directories(bin);
        std::filesystem::copy_file(binaryPath, bin / appName,
            std::filesystem::copy_options::overwrite_existing);
        std::filesystem::permissions(bin / appName,
            std::filesystem::perms::owner_all | std::filesystem::perms::group_read |
            std::filesystem::perms::group_exec | std::filesystem::perms::others_read |
            std::filesystem::perms::others_exec);
        std::ofstream appRun(appDir / "AppRun");
        appRun << "#!/bin/sh\n"
               << "HERE=\"$(CDPATH= cd -- \"$(dirname -- \"$0\")\" && pwd)\"\n"
               << "exec \"$HERE/usr/bin/" << appName << "\" \"$@\"\n";
        appRun.close();
        if (!appRun) throw std::runtime_error("PackageBuilder: falha ao gravar AppRun.");
        std::filesystem::permissions(appDir / "AppRun",
            std::filesystem::perms::owner_all | std::filesystem::perms::group_read |
            std::filesystem::perms::group_exec | std::filesystem::perms::others_read |
            std::filesystem::perms::others_exec);

        const auto squashfs = root / "payload.squashfs";
        run("mksquashfs", {appDir.string(), squashfs.string(), "-noappend",
            "-all-root", "-no-progress", "-comp", "zstd", "-Xcompression-level", "3"});
        requireFile(squashfs, "PackageBuilder: imagem SquashFS não foi criada.");
        std::ofstream output(outputPath, std::ios::binary | std::ios::trunc);
        appendFile(output, runtime);
        appendFile(output, squashfs);
        output.close();
        requireFile(outputPath, "PackageBuilder: AppImage não foi criado.");
        std::filesystem::permissions(outputPath,
            std::filesystem::perms::owner_all | std::filesystem::perms::group_read |
            std::filesystem::perms::group_exec | std::filesystem::perms::others_read |
            std::filesystem::perms::others_exec);
        std::filesystem::remove_all(root);
    } catch (...) {
        std::error_code ignored;
        std::filesystem::remove_all(root, ignored);
        throw;
    }
}

} // namespace titanium
