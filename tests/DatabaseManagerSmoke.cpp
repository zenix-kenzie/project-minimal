#include "../src/database/DatabaseManager.h"

#include <QCoreApplication>
#include <QTemporaryDir>
#include <QVariantMap>

#include <cstdio>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTemporaryDir temporaryDirectory;
    if (!temporaryDirectory.isValid()) {
        std::fprintf(stderr, "Could not create temporary test directory\n");
        return 1;
    }

    const QString databasePath = temporaryDirectory.filePath("contacts-test.db");
    DatabaseManager database;
    if (!database.open(databasePath)) {
        std::fprintf(stderr, "Database open failed: %s\n", qPrintable(database.lastError()));
        return 1;
    }
    if (!database.contacts().isEmpty()) {
        std::fprintf(stderr, "New database should have no contacts\n");
        return 1;
    }
    if (!database.addContact(QStringLiteral("Ada Lovelace"),
                             QStringLiteral("+1 555 0100"),
                             QStringLiteral("ada@example.test"))) {
        std::fprintf(stderr, "Adding contact failed: %s\n", qPrintable(database.lastError()));
        return 1;
    }

    const QVariantList contacts = database.contacts();
    if (contacts.size() != 1) {
        std::fprintf(stderr, "Expected one saved contact\n");
        return 1;
    }
    const QVariantMap contact = contacts.first().toMap();
    const int contactId = contact.value(QStringLiteral("id")).toInt();
    if (contact.value(QStringLiteral("displayName")).toString() != QStringLiteral("Ada Lovelace")
        || contact.value(QStringLiteral("phoneNumber")).toString() != QStringLiteral("+1 555 0100")
        || contact.value(QStringLiteral("email")).toString() != QStringLiteral("ada@example.test")) {
        std::fprintf(stderr, "Saved contact fields did not round-trip\n");
        return 1;
    }
    if (database.addContact(QString(), QString(), QString())) {
        std::fprintf(stderr, "Empty contact name should be rejected\n");
        return 1;
    }
    if (!database.deleteContact(contactId) || !database.contacts().isEmpty()) {
        std::fprintf(stderr, "Deleting contact failed: %s\n", qPrintable(database.lastError()));
        return 1;
    }

    if (!database.addCallHistoryEntry(QStringLiteral("Test Caller"), QStringLiteral("+1 555 0100"), 0)) {
        std::fprintf(stderr, "Adding call history entry failed: %s", qPrintable(database.lastError()));
        return 1;
    }
    const QVariantList calls = database.callHistory();
    if (calls.size() != 1
        || calls.first().toMap().value(QStringLiteral("displayName")).toString() != QStringLiteral("Test Caller")
        || calls.first().toMap().value(QStringLiteral("phoneNumber")).toString() != QStringLiteral("+1 555 0100")
        || calls.first().toMap().value(QStringLiteral("callType")).toInt() != 0) {
        std::fprintf(stderr, "Call history entry did not round-trip");
        return 1;
    }
    const int callId = calls.first().toMap().value(QStringLiteral("id")).toInt();
    if (!database.deleteCallHistoryEntry(callId) || !database.callHistory().isEmpty()) {
        std::fprintf(stderr, "Deleting call history entry failed: %s", qPrintable(database.lastError()));
        return 1;
    }

    if (!database.addMessage(QStringLiteral("Ada"), QStringLiteral("555-0100"),
                             QStringLiteral("Hello from the local demo."), 1)
        || database.messages().size() != 1
        || database.messages().first().toMap().value(QStringLiteral("body")).toString()
               != QStringLiteral("Hello from the local demo.")) {
        std::fprintf(stderr, "Message add/read failed");
        return 1;
    }
    if (database.addMessage(QStringLiteral("Ada"), QString(), QStringLiteral("   "), 0)) {
        std::fprintf(stderr, "Blank message body was accepted");
        return 1;
    }


    if (!database.setSetting(QStringLiteral("clock24"), QStringLiteral("0"))
        || database.setting(QStringLiteral("clock24"), QStringLiteral("1")) != QStringLiteral("0")) {
        std::fprintf(stderr, "Settings save/read failed");
        return 1;
    }

    database.close();
    if (!database.open(databasePath) || !database.contacts().isEmpty()) {
        std::fprintf(stderr, "Contact database did not reopen cleanly\n");
        return 1;
    }

    if (database.setting(QStringLiteral("clock24"), QStringLiteral("1")) != QStringLiteral("0")) {
        std::fprintf(stderr, "Settings persistence failed");
        return 1;
    }

    if (database.messages().size() != 1
        || !database.deleteMessage(database.messages().first().toMap().value(QStringLiteral("id")).toInt())
        || !database.messages().isEmpty()) {
        std::fprintf(stderr, "Message persistence/delete failed");
        return 1;
    }

    std::puts("Contacts database smoke test passed");
    return 0;
}
