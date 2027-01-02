#pragma once
#include <QDialog>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QJsonObject>
#include <QMap>
#include <QString>
#include <QPointF>
#include "storyloader.h"

class RoomNodeItem;

class WorldMapDialog : public QDialog {
    Q_OBJECT
public:
    explicit WorldMapDialog(const StoryLoader &loader, const QString &currentRoomId, QWidget *parent = nullptr);

    QString selectedRoomToOpen() const { return m_roomToOpen; }
    void onNodeMoved(const QString &roomId, const QPointF &newPos);
    void onNodeDoubleClicked(const QString &roomId);
    void onEmptyCellDoubleClicked(const QPointF &scenePos);

private:
    void rebuildMap();
    void openConnectRoomsDialog(const QString &preselectedFrom = QString());
    void saveNodePositions();

    const StoryLoader &m_loader;
    QString m_currentRoomId;
    QString m_roomToOpen;

    QGraphicsView *m_view = nullptr;
    QGraphicsScene *m_scene = nullptr;
    QJsonObject m_mapData;
    QMap<QString, RoomNodeItem *> m_nodeItems;
};
