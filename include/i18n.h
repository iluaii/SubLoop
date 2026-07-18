#pragma once
#include <QString>
#include <QSettings>
#include <QMap>

inline QString currentLanguage() {
    return QSettings().value("language", "ru").toString();
}

// Key -> {language -> text}. Every call site goes through translate("some.key")
// instead of a literal string, so swapping this for Qt Linguist's tr()/.ts files
// later only means changing this one function's implementation, not any call site.
inline const QMap<QString, QMap<QString, QString>>& translationTable() {
    static const QMap<QString, QMap<QString, QString>> table = {
        {"next_charge", {{"ru", "Далее"}, {"en", "Next"}}},
        {"filters", {{"ru", "Фильтры"}, {"en", "Filters"}}},
        {"all", {{"ru", "Все"}, {"en", "All"}}},
        {"add_tab", {{"ru", "+ Вкладка"}, {"en", "+ Tab"}}},
        {"settings", {{"ru", "Настройки"}, {"en", "Settings"}}},
        {"about", {{"ru", "О приложении"}, {"en", "About"}}},
        {"back", {{"ru", " Назад"}, {"en", " Back"}}},
        {"language", {{"ru", "Язык"}, {"en", "Language"}}},
        {"personalization", {{"ru", "Персонализация"}, {"en", "Personalization"}}},
        {"theme_dark", {{"ru", "Тёмная"}, {"en", "Dark"}}},
        {"theme_light", {{"ru", "Светлая"}, {"en", "Light"}}},
        {"default_currency", {{"ru", "Валюта по умолчанию"}, {"en", "Default currency"}}},
        {"date_format", {{"ru", "Формат даты"}, {"en", "Date format"}}},
        {"data_section", {{"ru", "Данные"}, {"en", "Data"}}},
        {"export_data", {{"ru", "Экспортировать данные"}, {"en", "Export data"}}},
        {"import_data", {{"ru", "Импортировать данные"}, {"en", "Import data"}}},
        {"delete_all_data", {{"ru", "Удалить все данные"}, {"en", "Delete all data"}}},
        {"import_statement", {{"ru", "Импорт выписки"}, {"en", "Import bank statement"}}},
        {"add_manually", {{"ru", "Добавить вручную"}, {"en", "Add subscription manually"}}},
        {"categories", {{"ru", "Категории"}, {"en", "Categories"}}},
        {"days_left_from", {{"ru", "Дней осталось от"}, {"en", "Days left from"}}},
        {"days_left_to", {{"ru", "Дней осталось до"}, {"en", "Days left to"}}},
        {"price_from", {{"ru", "Цена от"}, {"en", "Price from"}}},
        {"price_to", {{"ru", "Цена до"}, {"en", "Price to"}}},
        {"apply", {{"ru", "Применить"}, {"en", "Apply"}}},
        {"reset", {{"ru", "Сбросить"}, {"en", "Reset"}}},
        {"unlimited", {{"ru", "Не ограничено"}, {"en", "Unlimited"}}},
        {"new_category_name", {{"ru", "Название категории"}, {"en", "New category name"}}},
        {"new_category_title", {{"ru", "Новая категория"}, {"en", "New category"}}},
        {"rename", {{"ru", "Переименовать"}, {"en", "Rename"}}},
        {"delete", {{"ru", "Удалить"}, {"en", "Delete"}}},

        {"dialog_add_subscription", {{"ru", "Добавить подписку"}, {"en", "Add subscription"}}},
        {"dialog_edit_subscription", {{"ru", "Изменить подписку"}, {"en", "Edit subscription"}}},
        {"field_name", {{"ru", "Название"}, {"en", "Name"}}},
        {"field_owner", {{"ru", "Владелец (необязательно)"}, {"en", "Owner (optional)"}}},
        {"field_amount", {{"ru", "Сумма"}, {"en", "Amount"}}},
        {"field_currency", {{"ru", "Валюта"}, {"en", "Currency"}}},
        {"field_purchase_date", {{"ru", "Дата покупки"}, {"en", "Purchase date"}}},
        {"field_duration", {{"ru", "Длительность (дней)"}, {"en", "Duration (days)"}}},
        {"add", {{"ru", "Добавить"}, {"en", "Add"}}},
        {"continue", {{"ru", "Продолжить"}, {"en", "Continue"}}},
        {"fill_fields_title", {{"ru", "Заполните поля"}, {"en", "Fill in the fields"}}},
        {"fill_fields_body", {{"ru", "Укажите название и сумму подписки."}, {"en", "Please enter a name and amount."}}},

        {"export_success", {{"ru", "Данные успешно экспортированы."}, {"en", "Data exported successfully."}}},
        {"export_failed", {{"ru", "Не удалось экспортировать данные."}, {"en", "Failed to export data."}}},
        {"import_confirm_body", {
            {"ru", "Это действие заменит все текущие данные импортированными. Продолжить?"},
            {"en", "This will replace all current data with the imported file. Continue?"}
        }},
        {"clear_data_title", {{"ru", "Удаление данных"}, {"en", "Delete data"}}},
        {"clear_data_body", {
            {"ru", "Это действие удалит ВСЕ подписки, транзакции и категории без возможности восстановления. Продолжить?"},
            {"en", "This will permanently delete ALL subscriptions, transactions and categories. Continue?"}
        }},
        {"rename_category_title", {{"ru", "Переименовать категорию"}, {"en", "Rename category"}}},
        {"rename_category_label", {{"ru", "Новое имя:"}, {"en", "New name:"}}},
        {"delete_category_title", {{"ru", "Удалить категорию"}, {"en", "Delete category"}}},
        {"delete_category_body", {
            {"ru", "Удалить категорию \"%1\"? Подписки останутся, но потеряют эту категорию."},
            {"en", "Delete category \"%1\"? Subscriptions will remain but lose this category."}
        }},
        {"duplicate_transaction_title", {{"ru", "Возможный дубликат транзакции"}, {"en", "Possible duplicate transaction"}}},
        {"duplicate_transaction_body", {
            {"ru", "Транзакция \"%1\" на %2 от %3 уже существует. Импортировать всё равно?"},
            {"en", "A transaction \"%1\" for %2 on %3 already exists. Import it anyway?"}
        }},
        {"subscription_tracked_title", {{"ru", "Такой трекер уже есть"}, {"en", "Subscription already tracked"}}},
        {"subscription_tracked_body", {
            {"ru", "\"%1\" (%2) уже есть в списке. Добавить как отдельную запись?"},
            {"en", "\"%1\" (%2) is already in your list. Add it anyway as a separate entry?"}
        }},
        {"csv_files", {{"ru", "CSV файлы (*.csv)"}, {"en", "CSV files (*.csv)"}}},
        {"sqlite_files", {{"ru", "База данных SQLite (*.db)"}, {"en", "SQLite database (*.db)"}}},
        {"import_statement_title", {{"ru", "Импорт выписки"}, {"en", "Import statement"}}},
        {"bulk_import_summary", {
            {"ru", "Добавлено подписок: %1. Уже отслеживаемые пропущены — их можно найти и отредактировать в списке."},
            {"en", "Added %1 subscriptions. Already-tracked ones were skipped — find and edit them in the list."}
        }},

        {"reminder_title", {{"ru", "Скоро списание"}, {"en", "Upcoming charge"}}},
        {"reminder_body_plural", {
            {"ru", "\"%1\" (%2 %3) спишется через %4 дней."},
            {"en", "\"%1\" (%2 %3) renews in %4 days."}
        }},
        {"reminder_body_singular", {
            {"ru", "\"%1\" (%2 %3) спишется завтра."},
            {"en", "\"%1\" (%2 %3) renews tomorrow."}
        }},
        {"test_reminder_title", {{"ru", "Тестовое напоминание"}, {"en", "Test reminder"}}},
        {"test_reminder_body", {
            {"ru", "Если вы видите это уведомление, напоминания работают."},
            {"en", "If you can see this notification, reminders are working."}
        }},

        {"autostart", {{"ru", "Автозагрузка"}, {"en", "Start with system"}}},
        {"autostart_on", {{"ru", "Включена — нажмите, чтобы отключить"}, {"en", "Enabled — click to disable"}}},
        {"autostart_off", {{"ru", "Отключена — нажмите, чтобы включить"}, {"en", "Disabled — click to enable"}}},

        {"debug_menu", {{"ru", "Debug"}, {"en", "Debug"}}},
        {"debug_change_date", {{"ru", "Сменить дату", }, {"en", "Change date"}}},
        {"debug_reset_date", {{"ru", "Сбросить дату"}, {"en", "Reset date"}}},
        {"debug_test_reminder", {{"ru", "Протестировать напоминание"}, {"en", "Test reminder"}}},
        {"debug_check_reminders_now", {{"ru", "Проверить напоминания сейчас"}, {"en", "Check reminders now"}}},
        {"debug_date_title", {{"ru", "Симулированная дата"}, {"en", "Simulated date"}}},
        {"debug_date_label", {{"ru", "Приложение будет считать \"сегодня\" этой датой:"}, {"en", "The app will treat this date as \"today\":"}}},

        {"open_window", {{"ru", "Открыть"}, {"en", "Open"}}},
        {"quit", {{"ru", "Выход"}, {"en", "Quit"}}},
    };
    return table;
}

// Named "translate" rather than "tr" to avoid colliding with QObject::tr(), which
// every QWidget subclass already inherits.
inline QString translate(const QString& key) {
    const auto& table = translationTable();
    const auto entryIt = table.find(key);
    if (entryIt == table.end()) return key;

    const QString lang = currentLanguage();
    const auto langIt = entryIt->find(lang);
    if (langIt != entryIt->end()) return langIt.value();

    const auto fallbackIt = entryIt->find("en");
    return fallbackIt != entryIt->end() ? fallbackIt.value() : key;
}
