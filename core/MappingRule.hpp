#pragma once

#include "core/Controller.hpp"

namespace remapper {

    // input  = fizyczny przycisk naciskany przez użytkownika
    // output = przycisk, który ma "zobaczyć" gra
    struct MappingRule {
        Button input{};
        Button output{};
        bool enabled = true;

        bool operator==(const MappingRule&) const = default;
    };

}  // namespace remapper