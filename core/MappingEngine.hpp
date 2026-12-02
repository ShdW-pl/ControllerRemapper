#pragma once

#include <vector>

#include "core/Controller.hpp"
#include "core/MappingProfile.hpp"
#include "core/MappingRule.hpp"

namespace remapper {

    // Przekształca stan fizycznego kontrolera w stan, który ma zobaczyć gra.
    //
    // Zasady:
    //  1. Przycisk będący wejściem aktywnej reguły jest "konsumowany" - gra nie widzi
    //     jego oryginalnej funkcji (inaczej D-pad Right działałby też jako D-pad Right).
    //  2. Jeśli wejście reguły jest wciśnięte, wyjście reguły jest wciśnięte.
    //  3. Wszystkie reguły liczone są z tego samego stanu fizycznego, więc zamiana
    //     A<->B działa poprawnie i nic się nie powiela.
    //  4. Nieprzypisane przyciski przechodzą bez zmian.
    //
    // Silnik jest bezstanowy - zdarzenia "wciśnięty / przytrzymany / zwolniony"
    // można wyliczyć porównując wynik z poprzednią klatką (osobny moduł, później).
    class MappingEngine {
    public:
        MappingEngine() = default;
        explicit MappingEngine(const MappingProfile& profile);

        void SetRules(std::vector<MappingRule> rules);

        ButtonSet Apply(const ButtonSet& physical) const;

    private:
        std::vector<MappingRule> rules_;
    };

}  // namespace remapper