#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    // High-DPI scaling must be requested before the QApplication instance is
    // constructed; setting it afterwards has no effect.
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);

    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}
