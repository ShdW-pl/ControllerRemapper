#include <gtest/gtest.h>

#include "core/ProfileValidator.hpp"

using namespace remapper;

namespace {

    MappingProfile ValidProfile() {
        MappingProfile p;
        p.game = "Marvel's Spider-Man Remastered";
        p.controller = ControllerType::Xbox;
        p.mappings = { {Button::DPadRight, Button::RightStickClick, true} };
        return p;
    }

}  // namespace

TEST(ProfileValidator, ValidProfileHasNoIssues) {
    EXPECT_TRUE(ValidateProfile(ValidProfile()).empty());
}

TEST(ProfileValidator, SelfMappingIsError) {
    auto p = ValidProfile();
    p.mappings.push_back({ Button::A, Button::A, true });
    EXPECT_TRUE(HasErrors(ValidateProfile(p)));
}

TEST(ProfileValidator, DuplicateInputIsError) {
    auto p = ValidProfile();
    p.mappings.push_back({ Button::DPadRight, Button::A, true });
    EXPECT_TRUE(HasErrors(ValidateProfile(p)));
}

TEST(ProfileValidator, DuplicateInputInDisabledRuleIsFine) {
    auto p = ValidProfile();
    p.mappings.push_back({ Button::DPadRight, Button::A, false });
    EXPECT_FALSE(HasErrors(ValidateProfile(p)));
}

TEST(ProfileValidator, MissingGameIsOnlyWarning) {
    auto p = ValidProfile();
    p.game.clear();
    const auto issues = ValidateProfile(p);
    EXPECT_EQ(issues.size(), 1u);
    EXPECT_FALSE(HasErrors(issues));
}

TEST(ProfileValidator, UnsupportedSchemaVersionIsError) {
    auto p = ValidProfile();
    p.schemaVersion = 99;
    EXPECT_TRUE(HasErrors(ValidateProfile(p)));
}