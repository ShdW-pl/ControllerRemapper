#pragma once

#include <string>

#include "core/Controller.hpp"

namespace remapper {

    // Miejsce, do którego trafia przemapowane wejście (np. wirtualny kontroler).
    class IOutputProvider {
    public:
        virtual ~IOutputProvider() = default;

        virtual bool Initialize(std::string& error) = 0;

        // Ustawia stan wyjściowy: te przyciski są wciśnięte, pozostałe puszczone.
        virtual bool Submit(const ButtonSet& state) = 0;
    };

}  // namespace remapper