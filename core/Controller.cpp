#include "core/Controller.hpp"

#include <array>

namespace remapper {

    namespace {

        constexpr std::array<std::string_view, kButtonCount> kButtonNames = {
            "A", "B", "X", "Y",
            "LeftBumper", "RightBumper",
            "LeftStickClick", "RightStickClick",
            "Back", "Start", "Guide",
            "DPadUp", "DPadDown", "DPadLeft", "DPadRight",
        };

    }  // namespace

    std::string_view ToString(Button button) {
        const auto index = IndexOf(button);
        return index < kButtonCount ? kButtonNames[index] : std::string_view{};
    }

    std::optional<Button> ButtonFromString(std::string_view name) {
        for (std::size_t i = 0; i < kButtonCount; ++i) {
            if (kButtonNames[i] == name) {
                return static_cast<Button>(i);
            }
        }
        return std::nullopt;
    }

    std::string_view ToString(ControllerType type) {
        switch (type) {
        case ControllerType::Xbox: return "Xbox";
        case ControllerType::PlayStation5: return "PlayStation5";
        }
        return {};
    }

    std::optional<ControllerType> ControllerTypeFromString(std::string_view name) {
        if (name == "Xbox") return ControllerType::Xbox;
        if (name == "PlayStation5") return ControllerType::PlayStation5;
        return std::nullopt;
    }

}  // namespace remapper