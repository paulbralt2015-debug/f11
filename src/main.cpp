#include "MainWindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Classic Video Player");
    QApplication::setOrganizationName("ClassicVideoPlayer");

    MainWindow window;
    window.resize(1100, 700);
    window.show();

    return app.exec();
}
