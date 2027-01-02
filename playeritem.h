#pragma once

#include <QGraphicsItem>
#include <QPixmap>
#include <QPolygonF>
#include <QList>
#include <QTimer>
#include <QElapsedTimer>
#include <functional>

class PlayerItem : public QGraphicsItem {
public:
    explicit PlayerItem(QGraphicsItem *parent = nullptr);
    ~PlayerItem() override;

    void setSpriteSheet(const QString &imagePath, int frameCount = 1, int frameMs = 100);
    void setMoveSpeed(qreal pixelsPerSecond) { m_moveSpeed = pixelsPerSecond; }

    void walkTo(const QPointF &targetPos);
    void walkPath(const QList<QPointF> &waypoints);
    void setInputDirection(const QPointF &dir, const QList<QPolygonF> &walkboxes, int smoothIterations = 0);
    void stopWalking();
    bool isWalking() const { return m_isWalking; }

    std::function<void(const QPointF &)> onPositionChanged;
    std::function<void()> onArrived;

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

private:
    void updateTick();
    void updateDepthSorting();

    QPixmap m_spriteSheet;
    int m_frameCount = 1;
    int m_currentFrame = 0;
    int m_frameWidth = 0;
    int m_frameHeight = 0;
    int m_frameMs = 100;

    QTimer *m_tickTimer = nullptr;
    QElapsedTimer m_elapsedTimer;
    qint64 m_animAccumulatorMs = 0;

    QList<QPointF> m_waypoints;
    QPointF m_targetPos;
    QPointF m_inputDir;
    QList<QPolygonF> m_walkboxes;
    int m_smoothIterations = 0;
    qreal m_moveSpeed = 320.0;
    bool m_isWalking = false;
    bool m_facingLeft = false;
};
