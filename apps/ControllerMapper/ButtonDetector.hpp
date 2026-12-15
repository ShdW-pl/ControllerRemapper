#pragma once

#include <QObject>
#include <QString>
#include <QTimer>

#include "core/Controller.hpp"
#include "input/ControllerInputProvider.hpp"

// Co 10 ms odpytuje kontroler (SDL3) i zgłasza sygnałami:
//  - nowo wciśnięty przycisk (do wykrywania przycisków podczas konfiguracji),
//  - podłączenie i odłączenie pada.
class ButtonDetector : public QObject {
    Q_OBJECT

public:
    explicit ButtonDetector(QObject* parent = nullptr);

    // Zwraca false, jeśli nie udało się uruchomić odczytu (komunikat w *error).
    bool start(QString* error);

    bool isConnected() const { return provider_.IsConnected(); }
    QString deviceName() const { return QString::fromStdString(provider_.DeviceName()); }

signals:
    void buttonPressed(remapper::Button button);
    void connectionChanged(bool connected, const QString& deviceName);

private:
    void poll();

    remapper::ControllerInputProvider provider_;
    QTimer timer_;
    remapper::ButtonSet last_;
    bool wasConnected_ = false;
};