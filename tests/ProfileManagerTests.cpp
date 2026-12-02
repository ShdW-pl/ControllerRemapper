#include <gtest/gtest.h>

#include <filesystem>

#include "core/ProfileManager.hpp"

using namespace remapper;

TEST(ProfileManager, ParsesExampleFromDocumentation) {
    const auto result = ParseProfile(R"({
      "schemaVersion": 1,
      "game": "Marvel's Spider-Man Remastered",
      "controller": "Xbox",
      "mappings": [
        { "input": "DPadRight", "output": "RightStickClick", "enabled": true }
      ]
    })");

    ASSERT_TRUE(result) << result.error;
    EXPECT_EQ(result.profile->game, "Marvel's Spider-Man Remastered");
    EXPECT_EQ(result.profile->controller, ControllerType::Xbox);
    ASSERT_EQ(result.profile->mappings.size(), 1u);
    EXPECT_EQ(result.profile->mappings[0].input, Button::DPadRight);
    EXPECT_EQ(result.profile->mappings[0].output, Button::RightStickClick);
}

TEST(ProfileManager, EnabledDefaultsToTrue) {
    const auto result = ParseProfile(R"({
      "schemaVersion": 1, "controller": "Xbox",
      "mappings": [ { "input": "A", "output": "B" } ]
    })");
    ASSERT_TRUE(result) << result.error;
    EXPECT_TRUE(result.profile->mappings[0].enabled);
}

TEST(ProfileManager, RejectsInvalidJson) {
    EXPECT_FALSE(ParseProfile("{ to nie jest json"));
}

TEST(ProfileManager, RejectsUnknownButton) {
    const auto result = ParseProfile(R"({
      "schemaVersion": 1, "controller": "Xbox",
      "mappings": [ { "input": "Banana", "output": "A" } ]
    })");
    EXPECT_FALSE(result);
    EXPECT_FALSE(result.error.empty());
}

TEST(ProfileManager, RejectsUnknownController) {
    EXPECT_FALSE(ParseProfile(R"({"schemaVersion":1,"controller":"Atari","mappings":[]})"));
}

TEST(ProfileManager, RejectsMissingMappings) {
    EXPECT_FALSE(ParseProfile(R"({"schemaVersion":1,"controller":"Xbox"})"));
}

TEST(ProfileManager, RoundTripThroughString) {
    MappingProfile original;
    original.game = "Test";
    original.controller = ControllerType::PlayStation5;
    original.mappings = { {Button::DPadRight, Button::RightStickClick, true},
                         {Button::X, Button::Y, false} };

    const auto parsed = ParseProfile(SerializeProfile(original));

    ASSERT_TRUE(parsed) << parsed.error;
    EXPECT_EQ(parsed.profile->game, original.game);
    EXPECT_EQ(parsed.profile->controller, original.controller);
    EXPECT_EQ(parsed.profile->mappings, original.mappings);
}

TEST(ProfileManager, SaveAndLoadFile) {
    const auto path = std::filesystem::temp_directory_path() / "remapper_test_profile.json";

    MappingProfile original;
    original.game = "Plik";
    original.mappings = { {Button::A, Button::B, true} };

    std::string error;
    ASSERT_TRUE(SaveProfile(original, path, error)) << error;

    const auto loaded = LoadProfile(path);
    ASSERT_TRUE(loaded) << loaded.error;
    EXPECT_EQ(loaded.profile->mappings, original.mappings);

    std::filesystem::remove(path);
}

TEST(ProfileManager, LoadMissingFileFails) {
    EXPECT_FALSE(LoadProfile("to_nie_istnieje_12345.json"));
}