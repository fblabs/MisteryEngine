#pragma once
#include <QDir>
#include <QJsonObject>
#include <QJsonArray>
#include <QString>

class StoryLoader {
public:
    explicit StoryLoader(const QString &storyFolderName);

    QJsonObject loadManifest() const;
    QJsonObject loadRoom(const QString &roomId) const;
    QJsonObject loadCharacters() const;
    QJsonObject loadItems() const;
    QString assetPath(const QString &relativePath) const;


    static QString storiesRootPath();
    static void setCustomStoriesRootPath(const QString &path);

    QString sourceStoryPath() const;
    bool saveRoomToDisk(const QString &roomId, const QJsonArray &hotspots, const QJsonArray &texts) const;
    bool saveItemsToDisk(const QJsonObject &itemsData) const;
    bool saveCharactersToDisk(const QJsonObject &charactersData) const;
    bool createOrUpdateRoomMetadata(const QString &roomId, const QString &title, const QString &bgPath, const QString &bgColor, bool isNewRoom) const;
    bool exportStandaloneQrc(const QString &outputQrcFilePath) const;




private:
    QJsonObject readTomlFile(const QString &filePath) const;
    QString m_storyFolderName;
    QDir m_storyDir;
};

