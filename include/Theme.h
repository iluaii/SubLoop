#pragma once
#include <QString>
#include <QSettings>

struct Theme {
    QString windowBackground;
    QString panelBackground;
    QString cardBackground;
    QString textPrimary;
    QString textSecondary;
    QString textMuted;
    QString accent;
    QString accentHover;
    QString border;
    QString separator;
    QString danger;
    QString tagBackground;
};

inline const Theme& darkTheme() {
    static const Theme t{
        "#161826", "#1e2030", "#161826",
        "#ffffff", "#cccccc", "#999999",
        "#6c5ce7", "#7d6ff0",
        "#34374f", "#ffffff", "#e05c5c",
        "#2a2d42"
    };
    return t;
}

inline const Theme& lightTheme() {
    static const Theme t{
        "#eef0f5", "#ffffff", "#ffffff",
        "#1a1a1a", "#4a4a4a", "#8a8a8a",
        "#6c5ce7", "#7d6ff0",
        "#dcdde3", "#dcdde3", "#d64545",
        "#eef0f5"
    };
    return t;
}

inline QString currentThemeName() {
    return QSettings().value("theme", "dark").toString();
}

inline bool isLightTheme() {
    return currentThemeName() == "light";
}

inline const Theme& currentTheme() {
    return isLightTheme() ? lightTheme() : darkTheme();
}

// One global stylesheet covering every widget in the app (main window, dialogs,
// dynamically-created cards) via type selectors and a handful of object names for
// pieces that need to stand out (the top bar, the FAB, menu buttons, ...).
inline QString buildAppStyleSheet(const Theme& t) {
    return QString(
        "QWidget { background-color: %1; color: %2; }"
        "QDialog { background-color: %1; }"
        "QLabel { background: transparent; }"
        "QPushButton { background: transparent; border: none; color: %2; }"
        "QPushButton:hover { color: %6; }"
        "QLineEdit, QSpinBox, QDoubleSpinBox, QDateEdit, QListWidget {"
        "  background-color: %3; color: %2; border: 1px solid %7; border-radius: 6px; padding: 4px; }"
        // Custom chevrons instead of the OS's default spin-box arrows, which
        // otherwise render as plain grey triangles that clash with the rest of the UI.
        "QSpinBox::up-button, QDoubleSpinBox::up-button, QDateEdit::up-button,"
        "QSpinBox::down-button, QDoubleSpinBox::down-button, QDateEdit::down-button {"
        "  border: none; background: transparent; width: 16px; }"
        "QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover, QDateEdit::up-button:hover,"
        "QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover, QDateEdit::down-button:hover {"
        "  background-color: %7; }"
        "QSpinBox::up-arrow, QDoubleSpinBox::up-arrow, QDateEdit::up-arrow {"
        "  image: url(:/icons/chevron-up.svg); width: 9px; height: 9px; }"
        "QSpinBox::down-arrow, QDoubleSpinBox::down-arrow, QDateEdit::down-arrow {"
        "  image: url(:/icons/chevron-down.svg); width: 9px; height: 9px; }"
        "QComboBox {"
        "  background-color: %3; color: %2; border: 1px solid %7;"
        "  border-radius: 8px; padding: 6px 12px; margin: 4px 12px; }"
        "QComboBox:hover, QComboBox:focus { border-color: %6; }"
        "QComboBox::drop-down { border: none; width: 28px; }"
        "QComboBox::down-arrow { image: url(:/icons/chevron-down.svg); width: 11px; height: 11px; }"
        "QComboBox QAbstractItemView {"
        "  background-color: %3; color: %2; border: 1px solid %7;"
        "  border-radius: 8px; selection-background-color: %6; outline: none; }"
        "#subscriptionList { background-color: %4; border: none; outline: none; padding: 0; }"
        "#subscriptionList::item { border: none; border-top: 1px solid %8; outline: none; }"
        "#topBar, #sideMenu { background-color: %5; }"
        "#separator { background-color: %8; }"
        "#fab { background-color: %6; border-radius: 28px; }"
        "#fab:hover { background-color: %9; }"
        "#menuButton { color: %10; text-align: left; padding: 12px; }"
        "#menuButton:hover, #menuButton:pressed { color: %6; }"
        "#dangerButton { color: %11; }"
        "#primaryButton { background-color: %6; color: white; border-radius: 8px; padding: 8px 16px; }"
        "#primaryButton:hover { background-color: %9; color: white; }"
    )
        .arg(t.windowBackground)
        .arg(t.textPrimary)
        .arg(t.panelBackground)
        .arg(t.cardBackground)
        .arg(t.panelBackground)
        .arg(t.accent)
        .arg(t.border)
        .arg(t.separator)
        .arg(t.accentHover)
        .arg(t.textSecondary)
        .arg(t.danger);
}
