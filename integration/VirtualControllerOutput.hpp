#pragma once

#include <memory>
#include <string>

#include "integration/IOutputProvider.hpp"

namespace remapper {

    // Wirtualny kontroler Xbox 360 (przez sterownik ViGEmBus).
    // Gra widzi go jak zwykłego pada Xbox, niezależnie od tego, jaki pad jest
    // fizycznie podłączony.
    class VirtualControllerOutput final : public IOutputProvider {
    public:
        VirtualControllerOutput();
        ~VirtualControllerOutput() override;

        VirtualControllerOutput(const VirtualControllerOutput&) = delete;
        VirtualControllerOutput& operator=(const VirtualControllerOutput&) = delete;

        bool Initialize(std::string& error) override;
        bool Submit(const ButtonSet& state) override;

    private:
        struct Impl;  // ukrywa nagłówki Windows i ViGEm
        std::unique_ptr<Impl> impl_;
    };

}  // namespace remapper