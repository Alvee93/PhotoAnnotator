#include "ui/MainWindow.h"

#include <QApplication>

/**
 * @brief Application entry point.
 *
 * Enables High-DPI scaling, creates the QApplication, shows the main window,
 * and starts the Qt event loop.
 */
int main(int argc, char *argv[])
{
    // High-DPI scaling must be requested before the QApplication instance is
    // constructed; setting it afterwards has no effect.
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);

    QApplication app(argc, argv);
    pa::ui::MainWindow window;
    window.show();
    return app.exec();
}
