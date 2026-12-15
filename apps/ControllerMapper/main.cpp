#include <QApplication>

#include "MainWindow.hpp"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Controller Mapper");

    MainWindow window;
    window.show();

    return app.exec();
}