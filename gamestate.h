#pragma once
#include <QSet>
#include <QString>
#include <QStringList>

class GameState {
public:
    void setCurrentRoom(const QString &roomId);
    QString currentRoom() const;

    void collectItem(const QString &itemId);
    bool isCollected(const QString &itemId) const;
    QStringList collectedItems() const;

    void setFlag(const QString &flag);
    bool hasFlag(const QString &flag) const;

    bool saveToDisk(const QString &storyId) const;
    bool loadFromDisk(const QString &storyId);

    void removeItem(const QString &itemId);


private:
    QString m_currentRoom = "studio";
    QSet<QString> m_collectedItems;
    QSet<QString> m_flags;
};
