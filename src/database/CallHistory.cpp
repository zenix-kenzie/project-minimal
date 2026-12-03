#include "DatabaseManager.h"

#include <QVariantMap>
#include <sqlite3.h>

QVariantList DatabaseManager::callHistory()
{
    QVariantList entries;
    if (!m_database) {
        m_lastError = QStringLiteral("Database is not open");
        return entries;
    }

    sqlite3_stmt *statement = nullptr;
    int result = sqlite3_prepare_v2(
        m_database,
        "SELECT id, display_name, phone_number, call_type, created_at "
        "FROM call_history ORDER BY created_at DESC, id DESC;",
        -1,
        &statement,
        nullptr);
    if (result != SQLITE_OK) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        return entries;
    }

    auto textAt = [statement](int column) {
        const auto *value = sqlite3_column_text(statement, column);
        return QString::fromUtf8(value ? reinterpret_cast<const char *>(value) : "");
    };

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        QVariantMap entry;
        entry.insert(QStringLiteral("id"), sqlite3_column_int(statement, 0));
        entry.insert(QStringLiteral("displayName"), textAt(1));
        entry.insert(QStringLiteral("phoneNumber"), textAt(2));
        entry.insert(QStringLiteral("callType"), sqlite3_column_int(statement, 3));
        entry.insert(QStringLiteral("createdAt"), textAt(4));
        entries.append(entry);
    }

    if (result != SQLITE_DONE)
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
    else
        m_lastError.clear();

    sqlite3_finalize(statement);
    return entries;
}

bool DatabaseManager::addCallHistoryEntry(const QString &displayName,
                                          const QString &phoneNumber,
                                          int callType)
{
    if (!m_database) {
        m_lastError = QStringLiteral("Database is not open");
        return false;
    }

    const QString name = displayName.trimmed();
    if (name.isEmpty() || callType < 0 || callType > 2) {
        m_lastError = QStringLiteral("A name and valid call type are required");
        return false;
    }

    sqlite3_stmt *statement = nullptr;
    int result = sqlite3_prepare_v2(
        m_database,
        "INSERT INTO call_history (display_name, phone_number, call_type) VALUES (?, ?, ?);",
        -1,
        &statement,
        nullptr);
    if (result == SQLITE_OK) {
        const QByteArray nameBytes = name.toUtf8();
        const QByteArray phoneBytes = phoneNumber.trimmed().toUtf8();
        sqlite3_bind_text(statement, 1, nameBytes.constData(), nameBytes.size(), SQLITE_TRANSIENT);
        sqlite3_bind_text(statement, 2, phoneBytes.constData(), phoneBytes.size(), SQLITE_TRANSIENT);
        sqlite3_bind_int(statement, 3, callType);
        result = sqlite3_step(statement);
    }

    sqlite3_finalize(statement);
    if (result != SQLITE_DONE) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        return false;
    }

    m_lastError.clear();
    emit callHistoryChanged();
    return true;
}

bool DatabaseManager::deleteCallHistoryEntry(int id)
{
    if (!m_database) {
        m_lastError = QStringLiteral("Database is not open");
        return false;
    }

    sqlite3_stmt *statement = nullptr;
    int result = sqlite3_prepare_v2(
        m_database, "DELETE FROM call_history WHERE id = ?;", -1, &statement, nullptr);
    if (result == SQLITE_OK) {
        sqlite3_bind_int(statement, 1, id);
        result = sqlite3_step(statement);
    }

    sqlite3_finalize(statement);
    if (result != SQLITE_DONE || sqlite3_changes(m_database) != 1) {
        m_lastError = result == SQLITE_DONE
            ? QStringLiteral("Call history entry not found")
            : QString::fromUtf8(sqlite3_errmsg(m_database));
        return false;
    }

    m_lastError.clear();
    emit callHistoryChanged();
    return true;
}
