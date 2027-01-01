#include "hotspotitem.h"
#include <QCursor>
#include <QGraphicsSceneMouseEvent>
#include <QImage>

HotspotItem::HotspotItem(const QString &id, const QPixmap &pixmap, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(pixmap, parent), m_id(id) {
    setAcceptHoverEvents(true);
    setShapeMode(QGraphicsPixmapItem::MaskShape);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
}

void HotspotItem::setEditMode(bool enabled) {
    m_editMode = enabled;
    setFlag(QGraphicsItem::ItemIsMovable, enabled);
    setFlag(QGraphicsItem::ItemIsSelectable, enabled);
}

void HotspotItem::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    if (m_editMode) {
        if (event->button() == Qt::LeftButton) {
            emit selectedInEdit(m_id);
        }
        QGraphicsPixmapItem::mousePressEvent(event);
        return;
    }

    if (event->button() == Qt::LeftButton) {
        emit clicked(m_id);
    } else if (event->button() == Qt::RightButton) {
        emit contextMenuRequested(m_id, event->screenPos());
    }
    QGraphicsPixmapItem::mousePressEvent(event);
}

void HotspotItem::hoverEnterEvent(QGraphicsSceneHoverEvent *) {
    setCursor(m_editMode ? Qt::SizeAllCursor : Qt::PointingHandCursor);
    emit hovered(m_id, true);
}

void HotspotItem::hoverLeaveEvent(QGraphicsSceneHoverEvent *) {
    unsetCursor();
    emit hovered(m_id, false);
}

QVariant HotspotItem::itemChange(GraphicsItemChange change, const QVariant &value) {
    if (change == ItemPositionHasChanged && m_editMode) {
        emit positionChanged(m_id, value.toPointF());
    }
    return QGraphicsPixmapItem::itemChange(change, value);
}

void HotspotItem::setupSpriteAnimation(const QPixmap &spriteSheet, int frameCount, int intervalMs, int targetW, int targetH)
{
    if (spriteSheet.isNull() || frameCount <= 1) return;

    m_frames.clear();
    int frameW = spriteSheet.width() / frameCount;
    int frameH = spriteSheet.height();

    for (int i = 0; i < frameCount; ++i) {
        QPixmap frame = spriteSheet.copy(i * frameW, 0, frameW, frameH);
        if (targetW > 0 && targetH > 0) {
            frame = frame.scaled(targetW, targetH, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        m_frames.append(frame);
    }

    if (m_frames.isEmpty()) return;

    m_currentFrame = 0;
    setPixmap(m_frames.first());

    if (!m_animTimer) {
        m_animTimer = new QTimer(this);
        connect(m_animTimer, &QTimer::timeout, this, [this]() {
            if (m_frames.isEmpty() || m_editMode) return;
            m_currentFrame = (m_currentFrame + 1) % m_frames.size();
            setPixmap(m_frames[m_currentFrame]);
        });
    }
    m_animTimer->start(qMax(30, intervalMs));
}

void HotspotItem::setInvisibleZone(bool invisible)
{
    setShapeMode(invisible ? QGraphicsPixmapItem::BoundingRectShape : QGraphicsPixmapItem::MaskShape);
    setOpacity(invisible ? 0.01 : 1.0);
}


