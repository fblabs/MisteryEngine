#pragma once
#include <QGraphicsPixmapItem>
#include <QObject>
#include <QString>
#include <QPoint>
#include <QPointF>
#include <QTimer>
#include <QList>
#include <QPixmap>

class HotspotItem : public QObject, public QGraphicsPixmapItem {
    Q_OBJECT
public:
    HotspotItem(const QString &id, const QPixmap &pixmap, QGraphicsItem *parent = nullptr);
    QString id() const { return m_id; }

    void setEditMode(bool enabled);
    void setInvisibleZone(bool invisible);
    void setupSpriteAnimation(const QPixmap &spriteSheet, int frameCount, int intervalMs, int targetW = -1, int targetH = -1);

signals:
    void clicked(const QString &id);
    void contextMenuRequested(const QString &id, const QPoint &globalPos);
    void hovered(const QString &id, bool isEntering);
    void positionChanged(const QString &id, QPointF newPos);
    void selectedInEdit(const QString &id);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void hoverEnterEvent(QGraphicsSceneHoverEvent *event) override;
    void hoverLeaveEvent(QGraphicsSceneHoverEvent *event) override;
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

private:
    QString m_id;
    bool m_editMode = false;
    QTimer *m_animTimer = nullptr;
    QList<QPixmap> m_frames;
    int m_currentFrame = 0;
};
