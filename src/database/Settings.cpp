#include "DatabaseManager.h"
#include <sqlite3.h>

QString DatabaseManager::setting(const QString &key, const QString &defaultValue) const
{
    if (!m_database || key.trimmed().isEmpty()) return defaultValue;
    sqlite3_stmt *statement = nullptr;
    const int result = sqlite3_prepare_v2(m_database,
        "SELECT value FROM app_settings WHERE key = ?1;", -1, &statement, nullptr);
    if (result != SQLITE_OK) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        return defaultValue;
    }
    const QByteArray keyBytes = key.trimmed().toUtf8();
    sqlite3_bind_text(statement, 1, keyBytes.constData(), keyBytes.size(), SQLITE_TRANSIENT);
    const int stepResult = sqlite3_step(statement);
    QString value = defaultValue;
    if (stepResult == SQLITE_ROW) {
        const auto *text = sqlite3_column_text(statement, 0);
        value = QString::fromUtf8(text ? reinterpret_cast<const char *>(text) : "");
        m_lastError.clear();
    } else if (stepResult == SQLITE_DONE) {
        m_lastError.clear();
    } else {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
    }
    sqlite3_finalize(statement);
    return value;
}

bool DatabaseManager::setSetting(const QString &key, const QString &value)
{
    if (!m_database || key.trimmed().isEmpty()) {
        m_lastError = QStringLiteral("A setting key is required.");
        return false;
    }
    sqlite3_stmt *statement = nullptr;
    const int result = sqlite3_prepare_v2(m_database,
        "INSERT INTO app_settings (key, value) VALUES (?1, ?2) "
        "ON CONFLICT(key) DO UPDATE SET value = excluded.value;",
        -1, &statement, nullptr);
    if (result != SQLITE_OK) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        return false;
    }
    const QByteArray keyBytes = key.trimmed().toUtf8();
    const QByteArray valueBytes = value.toUtf8();
    sqlite3_bind_text(statement, 1, keyBytes.constData(), keyBytes.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(statement, 2, valueBytes.constData(), valueBytes.size(), SQLITE_TRANSIENT);
    const int stepResult = sqlite3_step(statement);
    if (stepResult != SQLITE_DONE) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        sqlite3_finalize(statement);
        return false;
    }
    sqlite3_finalize(statement);
    m_lastError.clear();
    emit settingChanged(key.trimmed(), value);
    return true;
}
