#include <gtest/gtest.h>

#include "core/MappingEngine.hpp"

using namespace remapper;

namespace {

    ButtonSet Pressed(std::initializer_list<Button> buttons) {
        ButtonSet set;
        for (auto b : buttons) set.set(IndexOf(b));
        return set;
    }

    MappingEngine EngineWith(std::vector<MappingRule> rules) {
        MappingEngine engine;
        engine.SetRules(std::move(rules));
        return engine;
    }

}  // namespace

TEST(MappingEngine, NoRulesPassesInputThrough) {
    MappingEngine engine;
    const auto input = Pressed({ Button::A, Button::DPadUp });
    EXPECT_EQ(engine.Apply(input), input);
}

// Główny scenariusz projektu: D-pad Right -> R3.
TEST(MappingEngine, DPadRightBecomesRightStickClick) {
    auto engine = EngineWith({ {Button::DPadRight, Button::RightStickClick, true} });

    const auto result = engine.Apply(Pressed({ Button::DPadRight }));

    EXPECT_TRUE(result.test(IndexOf(Button::RightStickClick)));
    EXPECT_FALSE(result.test(IndexOf(Button::DPadRight)));  // oryginał nie jest powielany
}

TEST(MappingEngine, ReleasedInputProducesNoOutput) {
    auto engine = EngineWith({ {Button::DPadRight, Button::RightStickClick, true} });
    EXPECT_TRUE(engine.Apply(ButtonSet{}).none());
}

TEST(MappingEngine, UnmappedButtonsPassThrough) {
    auto engine = EngineWith({ {Button::DPadRight, Button::RightStickClick, true} });

    const auto result = engine.Apply(Pressed({ Button::A, Button::DPadRight }));

    EXPECT_TRUE(result.test(IndexOf(Button::A)));
    EXPECT_TRUE(result.test(IndexOf(Button::RightStickClick)));
}

TEST(MappingEngine, DisabledRuleIsIgnored) {
    auto engine = EngineWith({ {Button::DPadRight, Button::RightStickClick, false} });

    const auto input = Pressed({ Button::DPadRight });
    EXPECT_EQ(engine.Apply(input), input);
}

TEST(MappingEngine, SwapWorksWithoutDoubleApplication) {
    auto engine = EngineWith({ {Button::A, Button::B, true}, {Button::B, Button::A, true} });

    EXPECT_EQ(engine.Apply(Pressed({ Button::A })), Pressed({ Button::B }));
    EXPECT_EQ(engine.Apply(Pressed({ Button::B })), Pressed({ Button::A }));
    EXPECT_EQ(engine.Apply(Pressed({ Button::A, Button::B })), Pressed({ Button::A, Button::B }));
}

TEST(MappingEngine, BuildsFromProfile) {
    MappingProfile profile;
    profile.mappings = { {Button::X, Button::Y, true} };
    MappingEngine engine(profile);

    EXPECT_EQ(engine.Apply(Pressed({ Button::X })), Pressed({ Button::Y }));
}