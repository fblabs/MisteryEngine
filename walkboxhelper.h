#pragma once

#include <QPolygonF>
#include <QPointF>

class WalkboxHelper {
public:
    // Restituisce target se è dentro il poligono, altrimenti proietta sul bordo più vicino
    static QPointF clampToWalkbox(const QPolygonF &walkbox, const QPointF &target);

private:
    static QPointF closestPointOnSegment(const QPointF &p, const QPointF &a, const QPointF &b);
};

