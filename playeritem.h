#pragma once

#include <QGraphicsItem>
#include <QPixmap>
#include <QTimer>
#include <QElapsedTimer>
#include <functional>

class PlayerItem : public QGraphicsItem {
public:
    explicit PlayerItem(QGraphicsItem *parent = nullptr);
    ~PlayerItem() override;

    // Configurazione grafica e velocità
    void setSpriteSheet(const QString &imagePath, int frameCount = 1, int frameMs = 100);
    void setMoveSpeed(qreal pixelsPerSecond) { m_moveSpeed = pixelsPerSecond; }

    // Controllo movimento
    void walkTo(const QPointF &targetPos);
    void stopWalking();
    bool isWalking() const { return m_isWalking; }

    // Callback opzionali (sostituiscono i segnali di QObject)
    std::function<void(const QPointF &)> onPositionChanged;
    std::function<void()> onArrived;

    // Override obbligatori di QGraphicsItem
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

    QPointF m_targetPos;
    qreal m_moveSpeed = 320.0; // Pixel al secondo
    bool m_isWalking = false;
    bool m_facingLeft = false;
};
