#include "integration/VirtualControllerOutput.hpp"

#include <Windows.h>  // musi być przed nagłówkami ViGEm

#include <ViGEm/Client.h>

namespace remapper {

    namespace {

        struct ButtonLink {
            Button logical;
            USHORT xusb;
        };

        constexpr ButtonLink kLinks[] = {
            { Button::A, XUSB_GAMEPAD_A },
            { Button::B, XUSB_GAMEPAD_B },
            { Button::X, XUSB_GAMEPAD_X },
            { Button::Y, XUSB_GAMEPAD_Y },
            { Button::LeftBumper, XUSB_GAMEPAD_LEFT_SHOULDER },
            { Button::RightBumper, XUSB_GAMEPAD_RIGHT_SHOULDER },
            { Button::LeftStickClick, XUSB_GAMEPAD_LEFT_THUMB },
            { Button::RightStickClick, XUSB_GAMEPAD_RIGHT_THUMB },
            { Button::Back, XUSB_GAMEPAD_BACK },
            { Button::Start, XUSB_GAMEPAD_START },
            { Button::Guide, XUSB_GAMEPAD_GUIDE },
            { Button::DPadUp, XUSB_GAMEPAD_DPAD_UP },
            { Button::DPadDown, XUSB_GAMEPAD_DPAD_DOWN },
            { Button::DPadLeft, XUSB_GAMEPAD_DPAD_LEFT },
            { Button::DPadRight, XUSB_GAMEPAD_DPAD_RIGHT },
        };

        std::string DescribeError(VIGEM_ERROR error) {
            switch (error) {
            case VIGEM_ERROR_BUS_NOT_FOUND:
                return "Nie znaleziono sterownika ViGEmBus. Czy jest zainstalowany?";
            case VIGEM_ERROR_NO_FREE_SLOT:
                return "Brak wolnego miejsca na kolejny wirtualny kontroler.";
            case VIGEM_ERROR_BUS_VERSION_MISMATCH:
                return "Wersja sterownika ViGEmBus nie pasuje do biblioteki klienckiej.";
            case VIGEM_ERROR_BUS_ACCESS_FAILED:
                return "Brak dostępu do sterownika ViGEmBus.";
            default:
                return "Błąd ViGEm, kod: " + std::to_string(static_cast<unsigned long>(error));
            }
        }

    }  // namespace

    struct VirtualControllerOutput::Impl {
        PVIGEM_CLIENT client = nullptr;
        PVIGEM_TARGET target = nullptr;
    };

    VirtualControllerOutput::VirtualControllerOutput() : impl_(std::make_unique<Impl>()) {}

    VirtualControllerOutput::~VirtualControllerOutput() {
        if (impl_->client && impl_->target) {
            vigem_target_remove(impl_->client, impl_->target);
        }
        if (impl_->target) {
            vigem_target_free(impl_->target);
        }
        if (impl_->client) {
            vigem_disconnect(impl_->client);
            vigem_free(impl_->client);
        }
    }

    bool VirtualControllerOutput::Initialize(std::string& error) {
        impl_->client = vigem_alloc();
        if (!impl_->client) {
            error = "Nie udało się utworzyć klienta ViGEm (brak pamięci).";
            return false;
        }

        VIGEM_ERROR result = vigem_connect(impl_->client);
        if (!VIGEM_SUCCESS(result)) {
            error = DescribeError(result);
            vigem_free(impl_->client);
            impl_->client = nullptr;
            return false;
        }

        impl_->target = vigem_target_x360_alloc();
        if (!impl_->target) {
            error = "Nie udało się utworzyć wirtualnego kontrolera (brak pamięci).";
            return false;  // destruktor posprząta klienta
        }

        result = vigem_target_add(impl_->client, impl_->target);
        if (!VIGEM_SUCCESS(result)) {
            error = DescribeError(result);
            vigem_target_free(impl_->target);
            impl_->target = nullptr;
            return false;
        }
        return true;
    }

    bool VirtualControllerOutput::Submit(const ButtonSet& state) {
        if (!impl_->client || !impl_->target) return false;

        XUSB_REPORT report;
        XUSB_REPORT_INIT(&report);

        for (const auto& link : kLinks) {
            if (state.test(IndexOf(link.logical))) {
                report.wButtons |= link.xusb;
            }
        }
        // Triggery są u nas cyfrowe, więc wyjście to "wciśnięty do końca" albo zero.
        if (state.test(IndexOf(Button::LeftTrigger))) report.bLeftTrigger = 255;
        if (state.test(IndexOf(Button::RightTrigger))) report.bRightTrigger = 255;

        return VIGEM_SUCCESS(vigem_target_x360_update(impl_->client, impl_->target, report));
    }

}  // namespace remapper