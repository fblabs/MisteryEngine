#include "playeritem.h"
#include <QPainter>
#include <QLineF>

PlayerItem::PlayerItem(QGraphicsItem *parent)
    : QGraphicsItem(parent)
{
    m_tickTimer = new QTimer();
    m_tickTimer->setInterval(16); // ~60 FPS
    QObject::connect(m_tickTimer, &QTimer::timeout, [this]() {
        updateTick();
    });
}

PlayerItem::~PlayerItem()
{
    m_tickTimer->stop();
    delete m_tickTimer;
}

void PlayerItem::setSpriteSheet(const QString &imagePath, int frameCount, int frameMs)
{
    m_spriteSheet.load(imagePath);
    m_frameCount = qMax(1, frameCount);
    m_frameMs = qMax(10, frameMs);

    if (!m_spriteSheet.isNull()) {
        m_frameWidth = m_spriteSheet.width() / m_frameCount;
        m_frameHeight = m_spriteSheet.height();
    } else {
        m_frameWidth = 64;
        m_frameHeight = 128;
    }

    m_currentFrame = 0;
    prepareGeometryChange();
    updateDepthSorting();
    update();
}

QRectF PlayerItem::boundingRect() const
{
    // Punto (0,0) esattamente ai piedi (centro-basso)
    return QRectF(-m_frameWidth / 2.0, -m_frameHeight, m_frameWidth, m_frameHeight);
}

void PlayerItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    if (m_spriteSheet.isNull()) {
        painter->setBrush(Qt::cyan);
        painter->setPen(Qt::black);
        painter->drawRect(boundingRect());
        return;
    }

    QRectF sourceRect(m_currentFrame * m_frameWidth, 0, m_frameWidth, m_frameHeight);

    painter->save();
    if (m_facingLeft) {
        painter->scale(-1.0, 1.0);
    }
    painter->drawPixmap(boundingRect(), m_spriteSheet, sourceRect);
    painter->restore();
}

void PlayerItem::walkTo(const QPointF &targetPos)
{
    QLineF line(pos(), targetPos);
    if (line.length() < 2.0) {
        if (onArrived) onArrived();
        return;
    }

    m_targetPos = targetPos;

    if (targetPos.x() < pos().x() - 1.0) {
        m_facingLeft = true;
    } else if (targetPos.x() > pos().x() + 1.0) {
        m_facingLeft = false;
    }

    m_isWalking = true;
    m_elapsedTimer.restart();
    if (!m_tickTimer->isActive()) {
        m_tickTimer->start();
    }
}

void PlayerItem::stopWalking()
{
    m_isWalking = false;
    m_tickTimer->stop();
    m_currentFrame = 0;
    update();
}

void PlayerItem::updateTick()
{
    if (!m_isWalking) return;

    qint64 dtMs = m_elapsedTimer.restart();
    qreal dtSec = dtMs / 1000.0;

    // 1. Avanzamento animazione sprite
    if (m_frameCount > 1) {
        m_animAccumulatorMs += dtMs;
        if (m_animAccumulatorMs >= m_frameMs) {
            m_animAccumulatorMs %= m_frameMs;
            m_currentFrame = (m_currentFrame + 1) % m_frameCount;
        }
    }

    // 2. Calcolo spostamento lineare a velocità costante
    QLineF path(pos(), m_targetPos);
    qreal remainingDist = path.length();
    qreal stepDist = m_moveSpeed * dtSec;

    if (stepDist >= remainingDist) {
        setPos(m_targetPos);
        updateDepthSorting();
        if (onPositionChanged) onPositionChanged(pos());
        stopWalking();
        if (onArrived) onArrived();
        return;
    }

    path.setLength(stepDist);
    setPos(path.p2());
    updateDepthSorting();
    update();

    if (onPositionChanged) {
        onPositionChanged(pos());
    }
}

void PlayerItem::updateDepthSorting()
{
    setZValue(pos().y());
}

