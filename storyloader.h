#pragma once
#include <QDir>
#include <QList>
#include <QJsonObject>
#include <QJsonArray>
#include <QString>
#include <QPolygonF>
#include <QPointF>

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
    bool saveRoomToDisk(const QString &roomId,
                        const QJsonArray &hotspots,
                        const QJsonArray &texts,
                        const QList<QPolygonF> &editedWalkboxes = QList<QPolygonF>(),
                        int walkboxSmooth = 0,
                        const QPointF &editedPlayerStart = QPointF(-1, -1)) const;


    bool saveItemsToDisk(const QJsonObject &itemsData) const;
    bool saveCharactersToDisk(const QJsonObject &charactersData) const;
    bool createOrUpdateRoomMetadata(const QString &roomId,
                                    const QString &title,
                                    const QString &bgPath,
                                    const QString &bgColor,
                                    bool isNewRoom,
                                    const QJsonObject &playerConfig = QJsonObject()) const;

    bool exportStandaloneQrc(const QString &outputQrcFilePath) const;
    QJsonObject loadWorldMap() const;
    bool saveWorldMap(const QJsonObject &mapData) const;
    bool addDirectionalExitToRoom(const QString &fromRoomId, const QString &toRoomId, const QString &direction) const;
    bool removeConnectionBetweenRooms(const QString &fromRoomId, const QString &toRoomId, bool twoWay = true) const;






private:
    QJsonObject readTomlFile(const QString &filePath) const;
    QString m_storyFolderName;
    QDir m_storyDir;
};

