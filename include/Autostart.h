#pragma once
#include <QString>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QStandardPaths>
#include <QCoreApplication>

// Registers/unregisters SubLoop with the OS's autostart mechanism so reminder
// checks can run even if the user never manually opens the app. Each platform
// has its own convention, so this is the one header with #ifdef branches instead
// of spreading platform checks through the rest of the codebase.

#if defined(Q_OS_WIN)
#include <QSettings>

inline bool isAutostartEnabled() {
    QSettings registry("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    return registry.contains("SubLoop");
}

inline bool setAutostartEnabled(bool enabled) {
    QSettings registry("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);

    if (!enabled) {
        registry.remove("SubLoop");
        return true;
    }

    const QString exePath = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    registry.setValue("SubLoop", QString("\"%1\" --minimized").arg(exePath));
    return true;
}

#elif defined(Q_OS_MACOS) || defined(Q_OS_MAC)
#include <QProcess>

inline QString autostartFilePath() {
    return QDir::homePath() + "/Library/LaunchAgents/com.subloop.app.plist";
}

inline bool isAutostartEnabled() {
    return QFile::exists(autostartFilePath());
}

inline bool setAutostartEnabled(bool enabled) {
    const QString path = autostartFilePath();

    if (!enabled) {
        QProcess::execute("launchctl", {"unload", path});
        return !QFile::exists(path) || QFile::remove(path);
    }

    QDir().mkpath(QFileInfo(path).absolutePath());

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;

    QTextStream out(&file);
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        << "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
        << "<plist version=\"1.0\">\n"
        << "<dict>\n"
        << "  <key>Label</key><string>com.subloop.app</string>\n"
        << "  <key>ProgramArguments</key>\n"
        << "  <array>\n"
        << "    <string>" << QCoreApplication::applicationFilePath() << "</string>\n"
        << "    <string>--minimized</string>\n"
        << "  </array>\n"
        << "  <key>RunAtLoad</key><true/>\n"
        << "</dict>\n"
        << "</plist>\n";
    file.close();

    QProcess::execute("launchctl", {"load", path});
    return true;
}

#else // Linux and other freedesktop.org-compliant desktops

inline QString autostartFilePath() {
    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    return configDir + "/autostart/subloop.desktop";
}

inline bool isAutostartEnabled() {
    return QFile::exists(autostartFilePath());
}

inline bool setAutostartEnabled(bool enabled) {
    const QString path = autostartFilePath();

    if (!enabled) {
        return !QFile::exists(path) || QFile::remove(path);
    }

    QDir().mkpath(QFileInfo(path).absolutePath());

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;

    QTextStream out(&file);
    out << "[Desktop Entry]\n"
        << "Type=Application\n"
        << "Name=SubLoop\n"
        << "Exec=\"" << QCoreApplication::applicationFilePath() << "\" --minimized\n"
        << "X-GNOME-Autostart-enabled=true\n"
        << "NoDisplay=false\n";

    return true;
}

#endif
