#pragma once

#include "titanium/CAPI.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace titanium::abi {

struct Version {
    std::uint32_t major;
    std::uint32_t minor;
    std::uint32_t patch;
    std::string compiler;
};

inline Version version() {
    TITANIUM_ABI_VersionInfo info{};
    info.struct_size = sizeof(info);
    const auto status = titanium_abi_get_version(&info);
    if (status != TITANIUM_ABI_OK)
        throw std::runtime_error("Unable to query Titanium ABI version");
    return {info.abi_major, info.abi_minor, info.abi_patch,
            info.compiler_version == nullptr ? std::string{} : info.compiler_version};
}

inline void validate(std::string_view source) {
    std::vector<std::uint8_t> diagnostic(1024u, 0u);
    const TITANIUM_ABI_BytesView input{
        reinterpret_cast<const std::uint8_t*>(source.data()),
        static_cast<std::uint64_t>(source.size())
    };
    const TITANIUM_ABI_MutableBytes output{diagnostic.data(),
                                           static_cast<std::uint64_t>(diagnostic.size())};
    std::uint64_t required = 0;
    const auto status = titanium_abi_validate_source(input, output, &required);
    if (status != TITANIUM_ABI_OK) {
        std::string message(reinterpret_cast<const char*>(diagnostic.data()));
        if (required > diagnostic.size() && required <= 1024u * 1024u) {
            diagnostic.assign(static_cast<std::size_t>(required), 0u);
            const TITANIUM_ABI_MutableBytes expanded{
                diagnostic.data(), static_cast<std::uint64_t>(diagnostic.size())};
            (void)titanium_abi_validate_source(input, expanded, &required);
            message.assign(reinterpret_cast<const char*>(diagnostic.data()));
        }
        throw std::runtime_error(message.empty() ? "Titanium source validation failed" : message);
    }
}

} // namespace titanium::abi
