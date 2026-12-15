#include "MainWindow.hpp"

#include <QAction>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QStatusBar>
#include <QVBoxLayout>

#include <filesystem>

#include "ButtonDetector.hpp"
#include "ProfileEditor.hpp"
#include "core/ProfileManager.hpp"
#include "core/ProfileValidator.hpp"

using namespace remapper;

namespace {

    std::filesystem::path ToFsPath(const QString& path) {
        return std::filesystem::path(path.toStdU16String());
    }

    QString DefaultDir() {
        return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    }

    // Okno z własnymi, polskimi napisami na przyciskach. Zwraca indeks wybranego przycisku
    // (0 = pierwszy z listy) albo -1, gdy okno zamknięto.
    int Ask(QWidget* parent, const QString& title, const QString& text, const QStringList& labels) {
        QMessageBox box(QMessageBox::Question, title, text, QMessageBox::NoButton, parent);
        QList<QPushButton*> buttons;
        for (int i = 0; i < labels.size(); ++i) {
            const auto role = (i == labels.size() - 1) ? QMessageBox::RejectRole : QMessageBox::AcceptRole;
            buttons.append(box.addButton(labels[i], role));
        }
        box.exec();
        return buttons.indexOf(qobject_cast<QPushButton*>(box.clickedButton()));
    }

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    resize(760, 600);

    detector_ = new ButtonDetector(this);
    editor_ = new ProfileEditor(detector_, this);

    auto* central = new QWidget;
    auto* layout = new QVBoxLayout(central);
    layout->addWidget(editor_, 1);
    layout->addWidget(new QLabel("Walidacja profilu:"));
    issues_ = new QListWidget;
    issues_->setMaximumHeight(130);
    layout->addWidget(issues_);
    setCentralWidget(central);

    auto addAction = [this](QMenu* menu, const QString& text, const QKeySequence& shortcut,
        auto slot) {
            auto* action = menu->addAction(text);
            action->setShortcut(shortcut);
            connect(action, &QAction::triggered, this, slot);
        };
    auto* fileMenu = menuBar()->addMenu("&Plik");
    addAction(fileMenu, "&Nowy", QKeySequence::New, [this] { newProfile(); });
    addAction(fileMenu, "&Otwórz...", QKeySequence::Open, [this] { openProfile(); });
    addAction(fileMenu, "&Zapisz", QKeySequence::Save, [this] { save(); });
    addAction(fileMenu, "Zapisz &jako...", QKeySequence::SaveAs, [this] { saveAs(); });
    fileMenu->addSeparator();
    addAction(fileMenu, "Za&kończ", QKeySequence::Quit, [this] { close(); });

    padStatus_ = new QLabel("Brak kontrolera");
    statusBar()->addPermanentWidget(padStatus_);

    connect(editor_, &ProfileEditor::changed, this, &MainWindow::onEditorChanged);
    connect(detector_, &ButtonDetector::connectionChanged, this,
        [this](bool connected, const QString& name) {
            padStatus_->setText(connected ? "Kontroler: " + name : "Brak kontrolera");
        });

    QString error;
    if (!detector_->start(&error)) {
        padStatus_->setText("Odczyt kontrolera niedostępny: " + error);
    }

    refreshIssues();
    updateTitle();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (maybeSave()) event->accept(); else event->ignore();
}

void MainWindow::newProfile() {
    if (!maybeSave()) return;
    editor_->setProfile(MappingProfile{});
    filePath_.clear();
    dirty_ = false;
    refreshIssues();
    updateTitle();
}

void MainWindow::openProfile() {
    if (!maybeSave()) return;

    const QString path = QFileDialog::getOpenFileName(
        this, "Otwórz profil", filePath_.isEmpty() ? DefaultDir() : filePath_,
        "Profile JSON (*.json);;Wszystkie pliki (*)");
    if (path.isEmpty()) return;

    const auto result = LoadProfile(ToFsPath(path));
    if (!result) {
        QMessageBox::warning(this, "Nie udało się wczytać profilu",
            QString::fromStdString(result.error));
        return;
    }

    editor_->setProfile(*result.profile);
    filePath_ = path;
    dirty_ = false;
    refreshIssues();
    updateTitle();
    statusBar()->showMessage("Wczytano: " + path, 4000);
}

bool MainWindow::save() {
    return filePath_.isEmpty() ? saveAs() : writeTo(filePath_);
}

bool MainWindow::saveAs() {
    QString path = QFileDialog::getSaveFileName(
        this, "Zapisz profil", filePath_.isEmpty() ? DefaultDir() : filePath_,
        "Profile JSON (*.json)");
    if (path.isEmpty()) return false;
    if (!path.endsWith(".json", Qt::CaseInsensitive)) path += ".json";
    return writeTo(path);
}

bool MainWindow::writeTo(const QString& path) {
    const MappingProfile profile = editor_->profile();

    if (HasErrors(ValidateProfile(profile))) {
        const int choice = Ask(this, "Profil ma błędy",
            "Profil zawiera błędy (patrz lista walidacji). Zapisać mimo to?",
            { "Zapisz mimo to", "Anuluj" });
        if (choice != 0) return false;
    }

    std::string error;
    if (!SaveProfile(profile, ToFsPath(path), error)) {
        QMessageBox::warning(this, "Nie udało się zapisać profilu", QString::fromStdString(error));
        return false;
    }

    filePath_ = path;
    dirty_ = false;
    updateTitle();
    statusBar()->showMessage("Zapisano: " + path, 4000);
    return true;
}

bool MainWindow::maybeSave() {
    if (!dirty_) return true;
    const int choice = Ask(this, "Niezapisane zmiany",
        "Profil ma niezapisane zmiany. Zapisać je?",
        { "Zapisz", "Nie zapisuj", "Anuluj" });
    if (choice == 0) return save();
    return choice == 1;
}

void MainWindow::onEditorChanged() {
    dirty_ = true;
    refreshIssues();
    updateTitle();
}

void MainWindow::refreshIssues() {
    issues_->clear();
    const auto issues = ValidateProfile(editor_->profile());

    if (issues.empty()) {
        auto* item = new QListWidgetItem("Brak problemów.");
        item->setForeground(QColor(0, 128, 0));
        issues_->addItem(item);
        return;
    }
    for (const auto& issue : issues) {
        const bool isError = issue.severity == Severity::Error;
        auto* item = new QListWidgetItem((isError ? "[Błąd] " : "[Uwaga] ") +
            QString::fromStdString(issue.message));
        item->setForeground(isError ? QColor(200, 0, 0) : QColor(200, 120, 0));
        issues_->addItem(item);
    }
}

void MainWindow::updateTitle() {
    const QString name = filePath_.isEmpty() ? "Nowy profil" : QFileInfo(filePath_).fileName();
    setWindowTitle(name + (dirty_ ? "*" : "") + " - Controller Mapper");
}