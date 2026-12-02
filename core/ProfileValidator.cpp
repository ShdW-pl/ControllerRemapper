#include "core/ProfileValidator.hpp"

#include <algorithm>
#include <string>

namespace remapper {

    std::vector<ValidationIssue> ValidateProfile(const MappingProfile& profile) {
        std::vector<ValidationIssue> issues;

        if (profile.schemaVersion != kCurrentSchemaVersion) {
            issues.push_back({ Severity::Error,
                              "Nieobsługiwana wersja schematu profilu: " +
                                  std::to_string(profile.schemaVersion) });
        }

        if (profile.game.empty()) {
            issues.push_back({ Severity::Warning, "Profil nie ma nazwy gry." });
        }

        ButtonSet seenInputs;
        for (const auto& rule : profile.mappings) {
            if (!rule.enabled) {
                continue;
            }

            const std::string input(ToString(rule.input));

            if (rule.input == rule.output) {
                issues.push_back({ Severity::Error,
                                  "Przycisk " + input + " jest przypisany sam do siebie." });
            }

            if (seenInputs.test(IndexOf(rule.input))) {
                issues.push_back({ Severity::Error,
                                  "Przycisk " + input + " ma więcej niż jedno aktywne przypisanie." });
            }
            seenInputs.set(IndexOf(rule.input));
        }

        return issues;
    }

    bool HasErrors(const std::vector<ValidationIssue>& issues) {
        return std::any_of(issues.begin(), issues.end(),
            [](const ValidationIssue& i) { return i.severity == Severity::Error; });
    }

}  // namespace remapper