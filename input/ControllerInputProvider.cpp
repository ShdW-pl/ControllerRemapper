#include "input/ControllerInputProvider.hpp"

#include <SDL3/SDL.h>

namespace remapper {

    namespace {

        struct ButtonLink {
            SDL_GamepadButton sdl;
            Button logical;
        };

        // SDL używa nazw pozycyjnych: SOUTH = A (Xbox) = Cross (PS5) itd.
        constexpr ButtonLink kLinks[] = {
            { SDL_GAMEPAD_BUTTON_SOUTH, Button::A },
            { SDL_GAMEPAD_BUTTON_EAST, Button::B },
            { SDL_GAMEPAD_BUTTON_WEST, Button::X },
            { SDL_GAMEPAD_BUTTON_NORTH, Button::Y },
            { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, Button::LeftBumper },
            { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, Button::RightBumper },
            { SDL_GAMEPAD_BUTTON_LEFT_STICK, Button::LeftStickClick },
            { SDL_GAMEPAD_BUTTON_RIGHT_STICK, Button::RightStickClick },
            { SDL_GAMEPAD_BUTTON_BACK, Button::Back },
            { SDL_GAMEPAD_BUTTON_START, Button::Start },
            { SDL_GAMEPAD_BUTTON_GUIDE, Button::Guide },
            { SDL_GAMEPAD_BUTTON_DPAD_UP, Button::DPadUp },
            { SDL_GAMEPAD_BUTTON_DPAD_DOWN, Button::DPadDown },
            { SDL_GAMEPAD_BUTTON_DPAD_LEFT, Button::DPadLeft },
            { SDL_GAMEPAD_BUTTON_DPAD_RIGHT, Button::DPadRight },
        };

        // --- FRAGMENT 1: odczyt triggerów (wewnątrz anonimowej przestrzeni nazw) ---

        // Triggery SDL zwraca jako oś 0..32767. Zamieniamy je na "wciśnięty / puszczony"
        // z histerezą, żeby wartość drgająca w okolicy progu nie migała.
        constexpr Sint16 kTriggerPressThreshold = 10000;    // ok. 30%
        constexpr Sint16 kTriggerReleaseThreshold = 6500;   // ok. 20%

        bool ReadTrigger(SDL_Gamepad* pad, SDL_GamepadAxis axis, bool wasDown) {
            const Sint16 value = SDL_GetGamepadAxis(pad, axis);
            return wasDown ? value > kTriggerReleaseThreshold : value > kTriggerPressThreshold;
        }

    }  // namespace

    ControllerInputProvider::~ControllerInputProvider() {
        Close();
        if (initialized_) {
            SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
        }
    }

    bool ControllerInputProvider::Initialize(std::string& error) {
        // Bez okna SDL domyślnie nie dostaje zdarzeń pada w tle.
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");

        if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
            error = std::string("SDL_InitSubSystem nie powiodło się: ") + SDL_GetError();
            return false;
        }
        initialized_ = true;
        OpenFirstAvailable();
        return true;
    }

    void ControllerInputProvider::OpenFirstAvailable() {
        if (gamepad_) return;

        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        if (!ids) return;

        if (count > 0) {
            gamepad_ = SDL_OpenGamepad(ids[0]);
            if (gamepad_) {
                gamepadId_ = ids[0];
                const char* name = SDL_GetGamepadName(gamepad_);
                deviceName_ = name ? name : "Nieznany kontroler";
            }
        }
        SDL_free(ids);
    }

    // --- FRAGMENT 2: Close() z resetem stanu triggerów ---

    void ControllerInputProvider::Close() {
        if (gamepad_) {
            SDL_CloseGamepad(gamepad_);
            gamepad_ = nullptr;
            gamepadId_ = 0;
            deviceName_.clear();
            leftTriggerDown_ = false;
            rightTriggerDown_ = false;
        }
    }

    bool ControllerInputProvider::Poll(ButtonSet& state) {
        state.reset();

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
                OpenFirstAvailable();
            }
            else if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
                if (gamepad_ && event.gdevice.which == gamepadId_) {
                    Close();
                    OpenFirstAvailable();  // może jest drugi pad
                }
            }
        }

        if (!gamepad_) return false;

        // --- FRAGMENT 3: koniec Poll() - przyciski, a potem triggery ---

        for (const auto& link : kLinks) {
            if (SDL_GetGamepadButton(gamepad_, link.sdl)) {
                state.set(IndexOf(link.logical));
            }
        }

        leftTriggerDown_ = ReadTrigger(gamepad_, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, leftTriggerDown_);
        rightTriggerDown_ = ReadTrigger(gamepad_, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, rightTriggerDown_);
        if (leftTriggerDown_) state.set(IndexOf(Button::LeftTrigger));
        if (rightTriggerDown_) state.set(IndexOf(Button::RightTrigger));

        return true;
    }

}  // namespace remapper