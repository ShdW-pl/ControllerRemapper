// Game Input Bridge: odczyt kontrolera przez SDL3, zastosowanie profilu
// i (opcjonalnie, z flagą --virtual) wysyłanie wyniku do wirtualnego kontrolera.
//
// Użycie:
//   GameInputBridge.exe [profil.json] [--virtual]

#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <thread>

#include "core/MappingEngine.hpp"
#include "core/ProfileManager.hpp"
#include "core/ProfileValidator.hpp"
#include "input/ControllerInputProvider.hpp"

#ifdef REMAPPER_HAS_VIRTUAL_OUTPUT
#include "integration/VirtualControllerOutput.hpp"
#endif

using namespace remapper;

namespace {

    std::atomic<bool> g_running{ true };

    void OnSignal(int) { g_running = false; }

    std::string Describe(const ButtonSet& set) {
        if (set.none()) return "-";
        std::string text;
        for (std::size_t i = 0; i < kButtonCount; ++i) {
            if (set.test(i)) {
                if (!text.empty()) text += " + ";
                text += ToString(static_cast<Button>(i));
            }
        }
        return text;
    }

   /* MappingProfile DefaultProfile() {
        MappingProfile profile;
        profile.game = "Bez mapowania";
        profile.controller = ControllerType::Xbox;
        // Brak regul: wejscie przechodzi bez zmian.
        return profile;
    }*/
    MappingProfile DefaultProfile() {
        MappingProfile profile;
        profile.game = "Marvel's Spider-Man Remastered";
        profile.controller = ControllerType::Xbox;
        profile.mappings = { { Button::DPadRight, Button::RightStickClick, true } };
        return profile;
    }

}  // namespace

int main(int argc, char** argv) {
    std::signal(SIGINT, OnSignal);

    const char* profilePath = nullptr;
    bool useVirtual = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--virtual") {
            useVirtual = true;
        }
        else {
            profilePath = argv[i];
        }
    }

    MappingProfile profile = DefaultProfile();
    if (profilePath) {
        const auto loaded = LoadProfile(profilePath);
        if (!loaded) {
            std::cerr << "Nie udalo się wczytac profilu: " << loaded.error << '\n';
            return 1;
        }
        profile = *loaded.profile;
    }

    const auto issues = ValidateProfile(profile);
    for (const auto& issue : issues) {
        std::cerr << (issue.severity == Severity::Error ? "[BŁĄD] " : "[Uwaga] ")
            << issue.message << '\n';
    }
    if (HasErrors(issues)) return 1;

    // Najpierw otwieramy fizyczny pad, dopiero potem tworzymy wirtualny,
    // żeby bridge nie wziął wirtualnego za źródło wejścia.
    ControllerInputProvider input;
    std::string error;
    if (!input.Initialize(error)) {
        std::cerr << error << '\n';
        return 1;
    }

#ifdef REMAPPER_HAS_VIRTUAL_OUTPUT
    std::unique_ptr<VirtualControllerOutput> output;
    if (useVirtual) {
        output = std::make_unique<VirtualControllerOutput>();
        if (!output->Initialize(error)) {
            std::cerr << "Wirtualny kontroler: " << error << '\n';
            return 1;
        }
        std::cout << "Utworzono wirtualny kontroler Xbox 360.\n";
    }
#else
    if (useVirtual) {
        std::cerr << "Opcja --virtual jest dostępna tylko w Windows.\n";
        return 1;
    }
#endif

    MappingEngine engine(profile);

    std::cout << "Profil: " << profile.game << " (" << ToString(profile.controller) << ")\n";
    if (profile.mappings.empty()) {
        std::cout << "  (brak regul, wejscie przechodzi bez zmian)\n";
    }
    for (const auto& rule : profile.mappings) {
        std::cout << "  " << ToString(rule.input) << " -> " << ToString(rule.output)
            << (rule.enabled ? "" : " [wyłączona]") << '\n';
    }
    std::cout << "Wciskaj przyciski. Ctrl+C konczy.\n\n";

    bool wasConnected = false;
    ButtonSet lastPhysical;
    ButtonSet lastMapped;

    while (g_running) {
        ButtonSet physical;
        const bool connected = input.Poll(physical);

        if (connected != wasConnected) {
            wasConnected = connected;
            std::cout << (connected ? "Podlaczono: " + input.DeviceName()
                : std::string("Rozlaczono kontroler."))
                << '\n';
        }

        const ButtonSet mapped = engine.Apply(physical);

        if (physical != lastPhysical || mapped != lastMapped) {
            std::cout << "Fizyczny: " << Describe(physical)
                << "   |   Gra widzi: " << Describe(mapped) << '\n';
            lastPhysical = physical;
            lastMapped = mapped;

#ifdef REMAPPER_HAS_VIRTUAL_OUTPUT
            if (output) output->Submit(mapped);
#endif
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    std::cout << "\nZakończono.\n";
    return 0;
}