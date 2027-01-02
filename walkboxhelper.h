#pragma once

#include <QPolygonF>
#include <QPointF>
#include <QList>
#include <QPainterPath>

class WalkboxHelper {
public:
    // Smussa gli angoli di un poligono tramite algoritmo di Chaikin (0 = spigoli vivi, 1..3 = curve morbide)
    static QPolygonF smoothPolygon(const QPolygonF &poly, int iterations = 2);

    // Unisce più walkbox (anche sovrapposte) e applica l'eventuale curvatura in un unico perimetro
    static QList<QPolygonF> mergeWalkboxes(const QList<QPolygonF> &walkboxes, int smoothIterations = 0);

    // Versione singola (retrocompatibile)
    static QPointF clampToWalkbox(const QPolygonF &walkbox, const QPointF &target);

    // Versione multi-walkbox con curvatura
    static QPointF clampToWalkboxes(const QList<QPolygonF> &walkboxes, const QPointF &target, int smoothIterations = 0);

    // Calcola una lista di waypoint per aggirare gli angoli interni e seguire percorsi curvi
    static QList<QPointF> findPath(const QList<QPolygonF> &walkboxes,
                                   const QPointF &start,
                                   const QPointF &goal,
                                   int smoothIterations = 0);

private:
    static QPointF closestPointOnSegment(const QPointF &p, const QPointF &a, const QPointF &b);
    static bool isSegmentInsidePath(const QPainterPath &path, const QPointF &a, const QPointF &b);
};


