#include <QApplication>
#include "ui/MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    MainWindow window;
    window.setWindowTitle("InLinux Video Editor");
    window.resize(1280, 720);
    window.show();

    return app.exec();
}
