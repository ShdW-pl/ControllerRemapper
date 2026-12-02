#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "core/MappingProfile.hpp"

namespace remapper {

    struct ParseResult {
        std::optional<MappingProfile> profile;
        std::string error;  // niepusty, gdy profile == nullopt

        explicit operator bool() const { return profile.has_value(); }
    };

    ParseResult ParseProfile(std::string_view json);
    std::string SerializeProfile(const MappingProfile& profile);

    ParseResult LoadProfile(const std::filesystem::path& path);
    bool SaveProfile(const MappingProfile& profile, const std::filesystem::path& path,
        std::string& error);

}  // namespace remapper