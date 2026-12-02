#pragma once

#include <string>
#include <vector>

#include "core/MappingProfile.hpp"

namespace remapper {

    enum class Severity {
        Warning,  // profil zadziała, ale coś jest podejrzane
        Error,    // profilu nie należy używać
    };

    struct ValidationIssue {
        Severity severity;
        std::string message;
    };

    std::vector<ValidationIssue> ValidateProfile(const MappingProfile& profile);

    bool HasErrors(const std::vector<ValidationIssue>& issues);

}  // namespace remapper