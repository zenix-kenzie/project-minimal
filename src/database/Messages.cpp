#include "DatabaseManager.h"
#include <sqlite3.h>

QVariantList DatabaseManager::messages() const
{
    QVariantList entries;
    if (!m_database) return entries;
    sqlite3_stmt *statement = nullptr;
    const int result = sqlite3_prepare_v2(m_database,
        "SELECT id, display_name, phone_number, body, direction, created_at FROM messages ORDER BY created_at DESC, id DESC;",
        -1, &statement, nullptr);
    if (result != SQLITE_OK) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        return entries;
    }
    auto textAt = [statement](int column) {
        const auto *value = sqlite3_column_text(statement, column);
        return QString::fromUtf8(value ? reinterpret_cast<const char *>(value) : "");
    };
    int stepResult = SQLITE_OK;
    while ((stepResult = sqlite3_step(statement)) == SQLITE_ROW) {
        QVariantMap entry;
        entry.insert(QStringLiteral("id"), sqlite3_column_int(statement, 0));
        entry.insert(QStringLiteral("displayName"), textAt(1));
        entry.insert(QStringLiteral("phoneNumber"), textAt(2));
        entry.insert(QStringLiteral("body"), textAt(3));
        entry.insert(QStringLiteral("direction"), sqlite3_column_int(statement, 4));
        entry.insert(QStringLiteral("createdAt"), textAt(5));
        entries.append(entry);
    }
    if (stepResult != SQLITE_DONE) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        entries.clear();
    } else {
        m_lastError.clear();
    }
    sqlite3_finalize(statement);
    return entries;
}

bool DatabaseManager::addMessage(const QString &displayName, const QString &phoneNumber,
                                 const QString &body, int direction)
{
    if (!m_database || displayName.trimmed().isEmpty() || body.trimmed().isEmpty()
        || direction < 0 || direction > 1) {
        m_lastError = QStringLiteral("A name, message body, and valid direction are required.");
        return false;
    }
    sqlite3_stmt *statement = nullptr;
    const int result = sqlite3_prepare_v2(m_database,
        "INSERT INTO messages (display_name, phone_number, body, direction) VALUES (?1, ?2, ?3, ?4);",
        -1, &statement, nullptr);
    if (result != SQLITE_OK) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        return false;
    }
    const QByteArray name = displayName.trimmed().toUtf8();
    const QByteArray phone = phoneNumber.trimmed().toUtf8();
    const QByteArray messageBody = body.trimmed().toUtf8();
    sqlite3_bind_text(statement, 1, name.constData(), name.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(statement, 2, phone.constData(), phone.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(statement, 3, messageBody.constData(), messageBody.size(), SQLITE_TRANSIENT);
    sqlite3_bind_int(statement, 4, direction);
    const int stepResult = sqlite3_step(statement);
    if (stepResult != SQLITE_DONE) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        sqlite3_finalize(statement);
        return false;
    }
    sqlite3_finalize(statement);
    m_lastError.clear();
    emit messagesChanged();
    return true;
}

bool DatabaseManager::deleteMessage(int id)
{
    if (!m_database || id <= 0) {
        m_lastError = QStringLiteral("A valid message is required.");
        return false;
    }
    sqlite3_stmt *statement = nullptr;
    const int result = sqlite3_prepare_v2(m_database, "DELETE FROM messages WHERE id = ?1;",
                                          -1, &statement, nullptr);
    if (result != SQLITE_OK) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        return false;
    }
    sqlite3_bind_int(statement, 1, id);
    const int stepResult = sqlite3_step(statement);
    const bool deleted = stepResult == SQLITE_DONE && sqlite3_changes(m_database) == 1;
    if (!deleted) {
        m_lastError = stepResult == SQLITE_DONE ? QStringLiteral("Message was not found.")
                                                : QString::fromUtf8(sqlite3_errmsg(m_database));
    } else {
        m_lastError.clear();
    }
    sqlite3_finalize(statement);
    if (deleted) emit messagesChanged();
    return deleted;
}
