#include "walkboxhelper.h"
#include <QLineF>
#include <limits>

QPointF WalkboxHelper::clampToWalkbox(const QPolygonF &walkbox, const QPointF &target)
{
    // Se la stanza non ha una walkbox valida (meno di 3 punti), consente movimento libero
    if (walkbox.size() < 3) {
        return target;
    }

    // Se il click è già dentro l'area calpestabile, restituisci la destinazione esatta
    if (walkbox.containsPoint(target, Qt::OddEvenFill)) {
        return target;
    }

    // Altrimenti trova il punto sul perimetro più vicino al click
    QPointF bestPoint = target;
    qreal minDist = std::numeric_limits<qreal>::max();

    int count = walkbox.size();
    for (int i = 0; i < count; ++i) {
        QPointF a = walkbox[i];
        QPointF b = walkbox[(i + 1) % count];
        QPointF candidate = closestPointOnSegment(target, a, b);
        qreal dist = QLineF(target, candidate).length();

        if (dist < minDist) {
            minDist = dist;
            bestPoint = candidate;
        }
    }

    return bestPoint;
}

QPointF WalkboxHelper::closestPointOnSegment(const QPointF &p, const QPointF &a, const QPointF &b)
{
    QPointF ab = b - a;
    qreal abLenSq = ab.x() * ab.x() + ab.y() * ab.y();
    if (abLenSq < 1e-6) {
        return a;
    }

    qreal t = ((p.x() - a.x()) * ab.x() + (p.y() - a.y()) * ab.y()) / abLenSq;
    t = qBound(0.0, t, 1.0);
    return a + t * ab;
}
