#pragma once

#include <string>

#include "core/Controller.hpp"

namespace remapper {

    // Źródło fizycznego wejścia. Dzięki temu interfejsowi MappingCore i Bridge
    // nie zależą od SDL i można je testować atrapą.
    class IInputProvider {
    public:
        virtual ~IInputProvider() = default;

        // Odświeża stan. Zwraca true, jeśli kontroler jest podłączony.
        // `state` dostaje aktualnie wciśnięte przyciski (pusty, gdy brak pada).
        virtual bool Poll(ButtonSet& state) = 0;

        virtual bool IsConnected() const = 0;
        virtual std::string DeviceName() const = 0;
    };

}  // namespace remapper