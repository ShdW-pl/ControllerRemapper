#pragma once

#include <QMainWindow>
#include <QString>

class ButtonDetector;
class ProfileEditor;
class QCloseEvent;
class QLabel;
class QListWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void newProfile();
    void openProfile();
    bool save();
    bool saveAs();
    bool writeTo(const QString& path);
    bool maybeSave();

    void onEditorChanged();
    void refreshIssues();
    void updateTitle();

    ButtonDetector* detector_ = nullptr;
    ProfileEditor* editor_ = nullptr;
    QListWidget* issues_ = nullptr;
    QLabel* padStatus_ = nullptr;

    QString filePath_;
    bool dirty_ = false;
};