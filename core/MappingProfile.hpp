#pragma once

#include <string>
#include <vector>

#include "core/Controller.hpp"
#include "core/MappingRule.hpp"

namespace remapper {

    inline constexpr int kCurrentSchemaVersion = 1;

    struct MappingProfile {
        int schemaVersion = kCurrentSchemaVersion;
        std::string game;
        ControllerType controller = ControllerType::Xbox;
        std::vector<MappingRule> mappings;
    };

}  // namespace remapper