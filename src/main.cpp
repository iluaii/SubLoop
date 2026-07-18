#include <QApplication>
#include "MainWindow.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("SubLoop");
    QApplication::setApplicationName("SubLoop");
    // Autostart launches with this flag so the app starts as just a tray icon
    // (still checking reminders) instead of popping a window on login.
    QApplication::setQuitOnLastWindowClosed(false);

    const bool startMinimized = app.arguments().contains("--minimized");

    MainWindow window;
    window.resize(900, 600);
    if (!startMinimized) window.show();

    return app.exec();
}
