#include "DatabaseManager.h"

#include <QByteArray>
#include <sqlite3.h>

#include <array>

namespace {
constexpr int kCurrentDatabaseVersion = 5;

struct Migration {
    int version;
    const char *sql;
};

// Append new, ordered schema changes here as the application grows.
constexpr std::array<Migration, 5> kMigrations{{
    {1, R"SQL(
        CREATE TABLE IF NOT EXISTS app_metadata (
            id INTEGER PRIMARY KEY CHECK (id = 1),
            database_version INTEGER NOT NULL
        );
        INSERT OR IGNORE INTO app_metadata (id, database_version) VALUES (1, 0);
    )SQL"},
    {2, R"SQL(
        CREATE TABLE IF NOT EXISTS contacts (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            display_name TEXT NOT NULL CHECK (length(trim(display_name)) > 0),
            phone_number TEXT NOT NULL DEFAULT "",
            email TEXT NOT NULL DEFAULT "",
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );
        CREATE INDEX IF NOT EXISTS idx_contacts_display_name ON contacts(display_name COLLATE NOCASE);
    )SQL"},
        {3, R"SQL(
            CREATE TABLE IF NOT EXISTS call_history (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                display_name TEXT NOT NULL CHECK (length(trim(display_name)) > 0),
                phone_number TEXT NOT NULL,
                call_type INTEGER NOT NULL CHECK (call_type BETWEEN 0 AND 2),
                created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
            );
            CREATE INDEX IF NOT EXISTS idx_call_history_created_at
                ON call_history(created_at DESC, id DESC);
        )SQL"},
    {4, R"SQL(
        CREATE TABLE IF NOT EXISTS messages (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            display_name TEXT NOT NULL CHECK (length(trim(display_name)) > 0),
            phone_number TEXT NOT NULL DEFAULT "",
            body TEXT NOT NULL CHECK (length(trim(body)) > 0),
            direction INTEGER NOT NULL CHECK (direction BETWEEN 0 AND 1),
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );
        CREATE INDEX IF NOT EXISTS idx_messages_created_at
            ON messages(created_at DESC, id DESC);
    )SQL"},
    {5, R"SQL(
        CREATE TABLE IF NOT EXISTS app_settings (
            key TEXT PRIMARY KEY NOT NULL,
            value TEXT NOT NULL DEFAULT ""
        );
    )SQL"}
}};
}

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent), m_database(nullptr)
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::open(const QString &databasePath)
{
    close();

    const QByteArray path = databasePath.toUtf8();
    const int result = sqlite3_open_v2(
        path.constData(),
        &m_database,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
        nullptr);

    if (result != SQLITE_OK) {
        m_lastError = m_database
            ? QString::fromUtf8(sqlite3_errmsg(m_database))
            : QStringLiteral("Unable to allocate SQLite database handle");
        close();
        return false;
    }

    sqlite3_busy_timeout(m_database, 5000);
    if (!initialize()) {
        close();
        return false;
    }

    m_lastError.clear();
    return true;
}

void DatabaseManager::close()
{
    if (m_database) {
        sqlite3_close(m_database);
        m_database = nullptr;
    }
}

bool DatabaseManager::isOpen() const
{
    return m_database != nullptr;
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

bool DatabaseManager::initialize()
{
    auto execute = [this](const char *sql) {
        char *errorMessage = nullptr;
        const int result = sqlite3_exec(m_database, sql, nullptr, nullptr, &errorMessage);
        if (result != SQLITE_OK) {
            m_lastError = errorMessage
                ? QString::fromUtf8(errorMessage)
                : QString::fromUtf8(sqlite3_errmsg(m_database));
            sqlite3_free(errorMessage);
            return false;
        }
        return true;
    };
    auto rollback = [this, &execute]() {
        execute("ROLLBACK;");
        return false;
    };

    if (!execute("PRAGMA foreign_keys = ON;") || !execute("BEGIN IMMEDIATE;")) {
        return false;
    }
    if (!execute(
            "CREATE TABLE IF NOT EXISTS schema_migrations ("
            "version INTEGER PRIMARY KEY, "
            "applied_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);")) {
        return rollback();
    }

    bool metadataTableExists = false;
    sqlite3_stmt *statement = nullptr;
    int result = sqlite3_prepare_v2(
        m_database,
        "SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = 'app_metadata';",
        -1, &statement, nullptr);
    if (result == SQLITE_OK) {
        result = sqlite3_step(statement);
        metadataTableExists = result == SQLITE_ROW;
    }
    sqlite3_finalize(statement);
    if (result != SQLITE_ROW && result != SQLITE_DONE) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        return rollback();
    }

    int legacyVersion = 0;
    if (metadataTableExists) {
        statement = nullptr;
        result = sqlite3_prepare_v2(
            m_database,
            "SELECT database_version FROM app_metadata WHERE id = 1;",
            -1, &statement, nullptr);
        if (result == SQLITE_OK) {
            result = sqlite3_step(statement);
            if (result == SQLITE_ROW) {
                legacyVersion = sqlite3_column_int(statement, 0);
            }
        }
        sqlite3_finalize(statement);
        if (result != SQLITE_ROW && result != SQLITE_DONE) {
            m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
            return rollback();
        }
    }
    if (legacyVersion < 0 || legacyVersion > kCurrentDatabaseVersion) {
        m_lastError = QStringLiteral("Unsupported database version: %1").arg(legacyVersion);
        return rollback();
    }

    statement = nullptr;
    result = sqlite3_prepare_v2(
        m_database,
        "SELECT COALESCE(MAX(version), 0) FROM schema_migrations;",
        -1, &statement, nullptr);
    if (result == SQLITE_OK) {
        result = sqlite3_step(statement);
    }
    const int trackedVersion = result == SQLITE_ROW ? sqlite3_column_int(statement, 0) : -1;
    sqlite3_finalize(statement);
    if (trackedVersion < 0) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        return rollback();
    }

    // Adopt databases initialized by the earlier app_metadata-only version.
    if (trackedVersion == 0 && legacyVersion > 0) {
        statement = nullptr;
        result = sqlite3_prepare_v2(
            m_database,
            "INSERT INTO schema_migrations (version) VALUES (?1);",
            -1, &statement, nullptr);
        if (result == SQLITE_OK) {
            sqlite3_bind_int(statement, 1, legacyVersion);
            result = sqlite3_step(statement);
        }
        sqlite3_finalize(statement);
        if (result != SQLITE_DONE) {
            m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
            return rollback();
        }
    } else if (trackedVersion > legacyVersion) {
        m_lastError = QStringLiteral("Database migration history is inconsistent");
        return rollback();
    }

    for (const Migration &migration : kMigrations) {
        if (migration.version <= trackedVersion || migration.version <= legacyVersion) {
            continue;
        }
        if (!execute(migration.sql)) {
            return rollback();
        }

        statement = nullptr;
        result = sqlite3_prepare_v2(
            m_database,
            "UPDATE app_metadata SET database_version = ?1 WHERE id = 1;",
            -1, &statement, nullptr);
        if (result == SQLITE_OK) {
            sqlite3_bind_int(statement, 1, migration.version);
            result = sqlite3_step(statement);
        }
        sqlite3_finalize(statement);
        if (result != SQLITE_DONE || sqlite3_changes(m_database) != 1) {
            m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
            return rollback();
        }

        statement = nullptr;
        result = sqlite3_prepare_v2(
            m_database,
            "INSERT INTO schema_migrations (version) VALUES (?1);",
            -1, &statement, nullptr);
        if (result == SQLITE_OK) {
            sqlite3_bind_int(statement, 1, migration.version);
            result = sqlite3_step(statement);
        }
        sqlite3_finalize(statement);
        if (result != SQLITE_DONE) {
            m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
            return rollback();
        }
    }

    if (!execute("COMMIT;")) {
        return rollback();
    }
    return true;
}


QVariantList DatabaseManager::contacts()
{
    QVariantList result;
    if (!m_database) {
        return result;
    }

    sqlite3_stmt *statement = nullptr;
    const int prepareResult = sqlite3_prepare_v2(
        m_database,
        "SELECT id, display_name, phone_number, email FROM contacts "
        "ORDER BY display_name COLLATE NOCASE;",
        -1, &statement, nullptr);
    if (prepareResult != SQLITE_OK) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        return result;
    }

    int resultCode = SQLITE_ROW;
    while ((resultCode = sqlite3_step(statement)) == SQLITE_ROW) {
        result.append(QVariantMap{
            {QStringLiteral("id"), sqlite3_column_int(statement, 0)},
            {QStringLiteral("displayName"), QString::fromUtf8(
                 reinterpret_cast<const char *>(sqlite3_column_text(statement, 1)))},
            {QStringLiteral("phoneNumber"), QString::fromUtf8(
                 reinterpret_cast<const char *>(sqlite3_column_text(statement, 2)))},
            {QStringLiteral("email"), QString::fromUtf8(
                 reinterpret_cast<const char *>(sqlite3_column_text(statement, 3)))}
        });
    }
    if (resultCode != SQLITE_DONE) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
    }
    sqlite3_finalize(statement);
    return result;
}

bool DatabaseManager::addContact(const QString &displayName,
                                 const QString &phoneNumber,
                                 const QString &email)
{
    if (!m_database || displayName.trimmed().isEmpty()) {
        m_lastError = QStringLiteral("A contact name is required");
        return false;
    }

    sqlite3_stmt *statement = nullptr;
    int result = sqlite3_prepare_v2(
        m_database,
        "INSERT INTO contacts (display_name, phone_number, email) VALUES (?1, ?2, ?3);",
        -1, &statement, nullptr);
    if (result == SQLITE_OK) {
        const QByteArray name = displayName.trimmed().toUtf8();
        const QByteArray phone = phoneNumber.trimmed().toUtf8();
        const QByteArray emailAddress = email.trimmed().toUtf8();
        sqlite3_bind_text(statement, 1, name.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(statement, 2, phone.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(statement, 3, emailAddress.constData(), -1, SQLITE_TRANSIENT);
        result = sqlite3_step(statement);
    }
    sqlite3_finalize(statement);
    if (result != SQLITE_DONE) {
        m_lastError = QString::fromUtf8(sqlite3_errmsg(m_database));
        return false;
    }

    m_lastError.clear();
    emit contactsChanged();
    return true;
}

bool DatabaseManager::deleteContact(int id)
{
    if (!m_database || id <= 0) {
        m_lastError = QStringLiteral("Invalid contact");
        return false;
    }

    sqlite3_stmt *statement = nullptr;
    int result = sqlite3_prepare_v2(
        m_database, "DELETE FROM contacts WHERE id = ?1;", -1, &statement, nullptr);
    if (result == SQLITE_OK) {
        sqlite3_bind_int(statement, 1, id);
        result = sqlite3_step(statement);
    }
    sqlite3_finalize(statement);
    if (result != SQLITE_DONE || sqlite3_changes(m_database) != 1) {
        m_lastError = result == SQLITE_DONE
            ? QStringLiteral("Contact not found")
            : QString::fromUtf8(sqlite3_errmsg(m_database));
        return false;
    }

    m_lastError.clear();
    emit contactsChanged();
    return true;
}
