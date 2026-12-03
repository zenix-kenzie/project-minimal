#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QString>
#include <QVariantList>

struct sqlite3;

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    bool open(const QString &databasePath);
    void close();
    bool isOpen() const;
    QString lastError() const;

        Q_INVOKABLE QVariantList contacts();
    Q_INVOKABLE bool addContact(const QString &displayName,
                                const QString &phoneNumber,
                                const QString &email);
    Q_INVOKABLE bool deleteContact(int id);

    Q_INVOKABLE QVariantList callHistory();
    Q_INVOKABLE bool addCallHistoryEntry(const QString &displayName, const QString &phoneNumber, int callType);
    Q_INVOKABLE bool deleteCallHistoryEntry(int id);

    Q_INVOKABLE QVariantList messages() const;
    Q_INVOKABLE bool addMessage(const QString &displayName, const QString &phoneNumber,
                                const QString &body, int direction);
    Q_INVOKABLE bool deleteMessage(int id);

    Q_INVOKABLE QString setting(const QString &key, const QString &defaultValue = QString()) const;
    Q_INVOKABLE bool setSetting(const QString &key, const QString &value);

signals:
    void contactsChanged();
    void callHistoryChanged();
    void messagesChanged();
    void settingChanged(const QString &key, const QString &value);

private:
    bool initialize();

    sqlite3 *m_database;
    mutable QString m_lastError;
};

#endif // DATABASEMANAGER_H
