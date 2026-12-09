#pragma once

#include <bitset>
#include <cstddef>
#include <optional>
#include <string_view>

namespace remapper {

    enum class ControllerType {
        Xbox,
        PlayStation5,
    };

    // Nazwy logiczne przycisków (niezależne od sprzętu).
// Dla PS5: Cross=A, Circle=B, Square=X, Triangle=Y, L1/R1=Bumper,
// L3/R3=StickClick, L2/R2=Trigger, Create=Back, Options=Start, PS=Guide.
// Triggery są analogowe, ale tu traktujemy je jak przyciski (wciśnięty / puszczony,
// z progiem i histerezą w warstwie wejścia). Pełna wartość analogowa dojdzie później.
    enum class Button {
        A,
        B,
        X,
        Y,
        LeftBumper,
        RightBumper,
        LeftStickClick,
        RightStickClick,
        Back,
        Start,
        Guide,
        DPadUp,
        DPadDown,
        DPadLeft,
        DPadRight,
        LeftTrigger,
        RightTrigger,
        Count_  // znacznik końca - nie jest prawdziwym przyciskiem
    };

    inline constexpr std::size_t kButtonCount = static_cast<std::size_t>(Button::Count_);

    // Zbiór aktualnie wciśniętych przycisków.
    using ButtonSet = std::bitset<kButtonCount>;

    constexpr std::size_t IndexOf(Button b) { return static_cast<std::size_t>(b); }

    std::string_view ToString(Button button);
    std::optional<Button> ButtonFromString(std::string_view name);

    std::string_view ToString(ControllerType type);
    std::optional<ControllerType> ControllerTypeFromString(std::string_view name);

}  // namespace remapper