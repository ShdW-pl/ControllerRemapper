#pragma once

#include <string>

#include "input/IInputProvider.hpp"

struct SDL_Gamepad;  // deklaracja wyprzedzająca, żeby nagłówek nie ciągnął SDL

namespace remapper {

    // Odczyt pierwszego podłączonego kontrolera (Xbox / PS5) przez SDL3.
    // SDL mapuje oba na ten sam układ logiczny (A/B/X/Y, D-pad, ...).
    class ControllerInputProvider final : public IInputProvider {
    public:
        ControllerInputProvider() = default;
        ~ControllerInputProvider() override;

        ControllerInputProvider(const ControllerInputProvider&) = delete;
        ControllerInputProvider& operator=(const ControllerInputProvider&) = delete;

        bool Initialize(std::string& error);

        bool Poll(ButtonSet& state) override;
        bool IsConnected() const override { return gamepad_ != nullptr; }
        std::string DeviceName() const override { return deviceName_; }

    private:
        void OpenFirstAvailable();
        void Close();

        bool leftTriggerDown_ = false;
        bool rightTriggerDown_ = false;
        bool initialized_ = false;

        SDL_Gamepad* gamepad_ = nullptr;
        unsigned int gamepadId_ = 0;
        std::string deviceName_;
    };

}  // namespace remapper