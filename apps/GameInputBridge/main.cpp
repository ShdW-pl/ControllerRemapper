// PoC: odczyt kontrolera przez SDL3 + zastosowanie profilu + podgląd w konsoli.
// Jeszcze bez wirtualnego kontrolera - sprawdzamy tylko, że odczyt i mapowanie działają.

#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <string>
#include <thread>

#include "core/MappingEngine.hpp"
#include "core/ProfileManager.hpp"
#include "core/ProfileValidator.hpp"
#include "input/ControllerInputProvider.hpp"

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

    /*MappingProfile DefaultProfile() {
        MappingProfile profile;
        profile.game = "Marvel's Spider-Man Remastered";
        profile.controller = ControllerType::Xbox;
        profile.mappings = { { Button::DPadRight, Button::RightStickClick, true } };
        return profile;
    } */
    MappingProfile DefaultProfile() {
        MappingProfile profile;
        profile.game = "Bez mapowania";
        profile.controller = ControllerType::Xbox;
        // Brak reguł: wejście przechodzi bez zmian.
        return profile;
    }

}  // namespace

int main(int argc, char** argv) {
    std::signal(SIGINT, OnSignal);

    MappingProfile profile = DefaultProfile();
    if (argc > 1) {
        const auto loaded = LoadProfile(argv[1]);
        if (!loaded) {
            std::cerr << "Nie udało się wczytać profilu: " << loaded.error << '\n';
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

    ControllerInputProvider input;
    std::string error;
    if (!input.Initialize(error)) {
        std::cerr << error << '\n';
        return 1;
    }

    MappingEngine engine(profile);

    std::cout << "Profil: " << profile.game << " (" << ToString(profile.controller) << ")\n";
    if (profile.mappings.empty()) {
        std::cout << "  (brak reguł, wejście przechodzi bez zmian)\n";
    }
    for (const auto& rule : profile.mappings) {
        std::cout << "  " << ToString(rule.input) << " -> " << ToString(rule.output)
            << (rule.enabled ? "" : " [wyłączona]") << '\n';
    }
    std::cout << "Wciskaj przyciski. Ctrl+C konczy dzialanie programu.\n\n";

    bool wasConnected = false;
    ButtonSet lastPhysical;
    ButtonSet lastMapped;

    while (g_running) {
        ButtonSet physical;
        const bool connected = input.Poll(physical);

        if (connected != wasConnected) {
            wasConnected = connected;
            std::cout << (connected ? "Podłączono: " + input.DeviceName()
                : std::string("Rozłączono kontroler."))
                << '\n';
        }

        const ButtonSet mapped = engine.Apply(physical);

        if (physical != lastPhysical || mapped != lastMapped) {
            std::cout << "Fizyczny: " << Describe(physical)
                << "   |   Gra widzi: " << Describe(mapped) << '\n';
            lastPhysical = physical;
            lastMapped = mapped;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    std::cout << "\nZakończono.\n";
    return 0;
}