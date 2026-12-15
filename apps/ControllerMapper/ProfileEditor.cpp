#include "ProfileEditor.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "ButtonDetector.hpp"

using namespace remapper;

namespace {

    QString ButtonName(Button button) {
        const auto name = ToString(button);
        return QString::fromUtf8(name.data(), static_cast<qsizetype>(name.size()));
    }

    QComboBox* MakeButtonCombo(Button selected) {
        auto* combo = new QComboBox;
        for (std::size_t i = 0; i < kButtonCount; ++i) {
            combo->addItem(ButtonName(static_cast<Button>(i)), static_cast<int>(i));
        }
        combo->setCurrentIndex(static_cast<int>(IndexOf(selected)));
        return combo;
    }

    Button ComboButton(const QWidget* widget) {
        const auto* combo = qobject_cast<const QComboBox*>(widget);
        return static_cast<Button>(combo->currentData().toInt());
    }

}  // namespace

ProfileEditor::ProfileEditor(ButtonDetector* detector, QWidget* parent)
    : QWidget(parent), detector_(detector) {
    gameEdit_ = new QLineEdit;
    gameEdit_->setPlaceholderText("np. Marvel's Spider-Man Remastered");

    controllerCombo_ = new QComboBox;
    controllerCombo_->addItem("Xbox", static_cast<int>(ControllerType::Xbox));
    controllerCombo_->addItem("PlayStation 5", static_cast<int>(ControllerType::PlayStation5));

    auto* form = new QFormLayout;
    form->addRow("Gra:", gameEdit_);
    form->addRow("Kontroler:", controllerCombo_);

    table_ = new QTableWidget(0, 3);
    table_->setHorizontalHeaderLabels(
        { "Wejście (fizyczny przycisk)", "Wyjście (co zobaczy gra)", "Włączona" });
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* addButton = new QPushButton("Dodaj regułę");
    detectButton_ = new QPushButton("Dodaj przez wykrycie");
    auto* removeButton = new QPushButton("Usuń zaznaczoną");

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(addButton);
    buttons->addWidget(detectButton_);
    buttons->addWidget(removeButton);
    buttons->addStretch();

    hintLabel_ = new QLabel;
    hintLabel_->setWordWrap(true);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(form);
    layout->addWidget(table_, 1);
    layout->addLayout(buttons);
    layout->addWidget(hintLabel_);

    connect(gameEdit_, &QLineEdit::textChanged, this, [this] { notifyChanged(); });
    connect(controllerCombo_, &QComboBox::currentIndexChanged, this, [this] { notifyChanged(); });
    connect(addButton, &QPushButton::clicked, this, [this] {
        addRow(Button::A, Button::A, true);
        table_->selectRow(table_->rowCount() - 1);
        notifyChanged();
        });
    connect(removeButton, &QPushButton::clicked, this, [this] { removeSelectedRow(); });
    connect(detectButton_, &QPushButton::clicked, this, [this] {
        if (isDetecting()) cancelDetection(); else startDetection();
        });

    if (detector_) {
        padConnected_ = detector_->isConnected();
        connect(detector_, &ButtonDetector::buttonPressed, this, &ProfileEditor::onButtonDetected);
        connect(detector_, &ButtonDetector::connectionChanged, this,
            [this](bool connected, const QString&) { onConnectionChanged(connected); });
    }
    updateDetectUi();
}

void ProfileEditor::setProfile(const MappingProfile& profile) {
    loading_ = true;
    cancelDetection();

    gameEdit_->setText(QString::fromStdString(profile.game));
    const int index = controllerCombo_->findData(static_cast<int>(profile.controller));
    controllerCombo_->setCurrentIndex(index >= 0 ? index : 0);

    table_->setRowCount(0);
    for (const auto& rule : profile.mappings) {
        addRow(rule.input, rule.output, rule.enabled);
    }
    loading_ = false;
}

MappingProfile ProfileEditor::profile() const {
    MappingProfile result;
    result.game = gameEdit_->text().toStdString();
    result.controller = static_cast<ControllerType>(controllerCombo_->currentData().toInt());

    for (int row = 0; row < table_->rowCount(); ++row) {
        MappingRule rule;
        rule.input = ComboButton(table_->cellWidget(row, 0));
        rule.output = ComboButton(table_->cellWidget(row, 1));
        const auto* check = table_->cellWidget(row, 2)->findChild<QCheckBox*>();
        rule.enabled = check && check->isChecked();
        result.mappings.push_back(rule);
    }
    return result;
}

void ProfileEditor::addRow(Button input, Button output, bool enabled) {
    const int row = table_->rowCount();
    table_->insertRow(row);

    auto* inputCombo = MakeButtonCombo(input);
    auto* outputCombo = MakeButtonCombo(output);
    table_->setCellWidget(row, 0, inputCombo);
    table_->setCellWidget(row, 1, outputCombo);

    auto* holder = new QWidget;
    auto* holderLayout = new QHBoxLayout(holder);
    holderLayout->setContentsMargins(0, 0, 0, 0);
    holderLayout->setAlignment(Qt::AlignCenter);
    auto* check = new QCheckBox;
    check->setChecked(enabled);
    holderLayout->addWidget(check);
    table_->setCellWidget(row, 2, holder);

    connect(inputCombo, &QComboBox::currentIndexChanged, this, [this] { notifyChanged(); });
    connect(outputCombo, &QComboBox::currentIndexChanged, this, [this] { notifyChanged(); });
    connect(check, &QCheckBox::toggled, this, [this] { notifyChanged(); });
}

void ProfileEditor::removeSelectedRow() {
    const int row = table_->currentRow();
    if (row < 0) return;
    table_->removeRow(row);
    notifyChanged();
}

void ProfileEditor::startDetection() {
    if (!padConnected_) return;
    state_ = DetectState::WaitingForInput;
    updateDetectUi();
}

void ProfileEditor::cancelDetection() {
    state_ = DetectState::Idle;
    updateDetectUi();
}

void ProfileEditor::onButtonDetected(Button button) {
    if (state_ == DetectState::WaitingForInput) {
        pendingInput_ = button;
        state_ = DetectState::WaitingForOutput;
    }
    else if (state_ == DetectState::WaitingForOutput) {
        addRow(pendingInput_, button, true);
        table_->selectRow(table_->rowCount() - 1);
        state_ = DetectState::Idle;
        notifyChanged();
    }
    updateDetectUi();
}

void ProfileEditor::onConnectionChanged(bool connected) {
    padConnected_ = connected;
    if (!connected) state_ = DetectState::Idle;
    updateDetectUi();
}

void ProfileEditor::updateDetectUi() {
    detectButton_->setEnabled(padConnected_ || isDetecting());
    detectButton_->setText(isDetecting() ? "Anuluj wykrywanie" : "Dodaj przez wykrycie");

    switch (state_) {
    case DetectState::Idle:
        hintLabel_->setText(padConnected_
            ? "Kontroler podłączony. Użyj \"Dodaj przez wykrycie\", żeby wybrać przyciski na padzie."
            : "Podłącz kontroler, żeby wykrywać przyciski. Przyciski można też wybrać ręcznie z list.");
        break;
    case DetectState::WaitingForInput:
        hintLabel_->setText("Wciśnij na padzie przycisk WEJŚCIOWY - ten, który fizycznie naciskasz.");
        break;
    case DetectState::WaitingForOutput:
        hintLabel_->setText("Wybrano: " + ButtonName(pendingInput_) +
            ". Teraz wciśnij przycisk WYJŚCIOWY - to, co ma zobaczyć gra.");
        break;
    }
}

void ProfileEditor::notifyChanged() {
    if (!loading_) emit changed();
}