#pragma once
#include <QDate>
#include <QSettings>

// The app normally treats "today" as QDate::currentDate(), but debug mode lets a
// developer override it to test reminder milestones (10/5/1 days out) without
// waiting for the calendar to catch up. Everything that computes days-until-renewal
// should go through effectiveToday() instead of calling QDate::currentDate() directly.
inline QDate effectiveToday() {
    const QString override = QSettings().value("debugDateOverride").toString();
    if (override.isEmpty()) return QDate::currentDate();

    const QDate date = QDate::fromString(override, Qt::ISODate);
    return date.isValid() ? date : QDate::currentDate();
}

inline void setDebugDateOverride(const QDate& date) {
    QSettings().setValue("debugDateOverride", date.toString(Qt::ISODate));
}

inline void clearDebugDateOverride() {
    QSettings().remove("debugDateOverride");
}

inline bool hasDebugDateOverride() {
    return !QSettings().value("debugDateOverride").toString().isEmpty();
}
