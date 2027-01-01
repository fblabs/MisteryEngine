#include "gamestate.h"
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

void GameState::setCurrentRoom(const QString &roomId) {
    m_currentRoom = roomId;
}

QString GameState::currentRoom() const {
    return m_currentRoom;
}

void GameState::collectItem(const QString &itemId) {
    m_collectedItems.insert(itemId);
}

bool GameState::isCollected(const QString &itemId) const {
    return m_collectedItems.contains(itemId);
}

QStringList GameState::collectedItems() const {
    return m_collectedItems.values();
}

void GameState::setFlag(const QString &flag) {
    m_flags.insert(flag);
}

bool GameState::hasFlag(const QString &flag) const {
    return m_flags.contains(flag);
}

bool GameState::saveToDisk(const QString &storyId) const {
    QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(baseDir + "/" + storyId);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QJsonObject root;
    root["currentRoom"] = m_currentRoom;
    root["collectedItems"] = QJsonArray::fromStringList(m_collectedItems.values());
    root["flags"] = QJsonArray::fromStringList(m_flags.values());

    QFile file(dir.filePath("savegame.json"));
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    file.write(QJsonDocument(root).toJson());
    return true;
}

bool GameState::loadFromDisk(const QString &storyId) {
    QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QFile file(baseDir + "/" + storyId + "/savegame.json");
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    m_currentRoom = root["currentRoom"].toString("studio");

    m_collectedItems.clear();
    for (const QJsonValue &val : root["collectedItems"].toArray()) {
        m_collectedItems.insert(val.toString());
    }

    m_flags.clear();
    for (const QJsonValue &val : root["flags"].toArray()) {
        m_flags.insert(val.toString());
    }

    return true;
}

void GameState::removeItem(const QString &itemId) {
    m_collectedItems.remove(itemId);
}

