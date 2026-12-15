#pragma once

#include <QWidget>

#include "core/Controller.hpp"
#include "core/MappingProfile.hpp"

class ButtonDetector;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

// Edytor jednego profilu: nazwa gry, typ kontrolera i tabela reguł.
class ProfileEditor : public QWidget {
    Q_OBJECT

public:
    explicit ProfileEditor(ButtonDetector* detector, QWidget* parent = nullptr);

    void setProfile(const remapper::MappingProfile& profile);
    remapper::MappingProfile profile() const;

    // Tryb "dodaj przez wykrycie": najpierw przycisk wejściowy, potem wyjściowy.
    void startDetection();
    void cancelDetection();
    bool isDetecting() const { return state_ != DetectState::Idle; }

signals:
    void changed();

private:
    enum class DetectState { Idle, WaitingForInput, WaitingForOutput };

    void addRow(remapper::Button input, remapper::Button output, bool enabled);
    void removeSelectedRow();
    void onButtonDetected(remapper::Button button);
    void onConnectionChanged(bool connected);
    void updateDetectUi();
    void notifyChanged();

    ButtonDetector* detector_;
    QLineEdit* gameEdit_ = nullptr;
    QComboBox* controllerCombo_ = nullptr;
    QTableWidget* table_ = nullptr;
    QPushButton* detectButton_ = nullptr;
    QLabel* hintLabel_ = nullptr;

    bool loading_ = false;
    bool padConnected_ = false;
    DetectState state_ = DetectState::Idle;
    remapper::Button pendingInput_ = remapper::Button::A;
};