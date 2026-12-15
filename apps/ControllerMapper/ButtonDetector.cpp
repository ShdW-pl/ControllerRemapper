#include "ButtonDetector.hpp"

#include <string>

using namespace remapper;

ButtonDetector::ButtonDetector(QObject* parent) : QObject(parent) {
    connect(&timer_, &QTimer::timeout, this, &ButtonDetector::poll);
}

bool ButtonDetector::start(QString* error) {
    std::string message;
    if (!provider_.Initialize(message)) {
        if (error) *error = QString::fromStdString(message);
        return false;
    }
    timer_.start(10);
    return true;
}

void ButtonDetector::poll() {
    ButtonSet state;
    const bool connected = provider_.Poll(state);

    if (connected != wasConnected_) {
        wasConnected_ = connected;
        emit connectionChanged(connected, deviceName());
    }

    const ButtonSet newlyPressed = state & ~last_;
    for (std::size_t i = 0; i < kButtonCount; ++i) {
        if (newlyPressed.test(i)) {
            emit buttonPressed(static_cast<Button>(i));
        }
    }
    last_ = state;
}