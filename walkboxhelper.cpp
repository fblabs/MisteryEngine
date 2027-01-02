#include "walkboxhelper.h"
#include <QLineF>
#include <QVector>
#include <limits>


QPolygonF WalkboxHelper::smoothPolygon(const QPolygonF &poly, int iterations)
{
    if (poly.size() < 3 || iterations <= 0) return poly;

    QPolygonF current = poly;
    for (int it = 0; it < iterations; ++it) {
        QPolygonF next;
        int n = current.size();
        next.reserve(n * 2);
        for (int i = 0; i < n; ++i) {
            QPointF p0 = current[i];
            QPointF p1 = current[(i + 1) % n];
            // Taglio agli angoli al 25% e 75% (Chaikin corner cutting)
            next << (0.75 * p0 + 0.25 * p1);
            next << (0.25 * p0 + 0.75 * p1);
        }
        current = next;
    }
    return current;
}

QList<QPolygonF> WalkboxHelper::mergeWalkboxes(const QList<QPolygonF> &walkboxes, int smoothIterations)
{
    QPainterPath combined;
    combined.setFillRule(Qt::WindingFill);

    for (const QPolygonF &wb : walkboxes) {
        if (wb.size() < 3) continue;
        QPolygonF processed = smoothPolygon(wb, smoothIterations);
        QPainterPath p;
        p.addPolygon(processed);
        p.closeSubpath();
        combined = combined.united(p);
    }

    return combined.toFillPolygons();
}

QPointF WalkboxHelper::clampToWalkbox(const QPolygonF &walkbox, const QPointF &target)
{
    if (walkbox.size() < 3) return target;
    return clampToWalkboxes({walkbox}, target, 0);
}

QPointF WalkboxHelper::clampToWalkboxes(const QList<QPolygonF> &walkboxes, const QPointF &target, int smoothIterations)
{
    QList<QPolygonF> merged = mergeWalkboxes(walkboxes, smoothIterations);
    if (merged.isEmpty()) return target;

    for (const QPolygonF &poly : merged) {
        if (poly.containsPoint(target, Qt::WindingFill)) {
            return target;
        }
    }

    QPointF bestPoint = target;
    qreal minDist = std::numeric_limits<qreal>::max();

    for (const QPolygonF &poly : merged) {
        int count = poly.size();
        for (int i = 0; i < count; ++i) {
            QPointF a = poly[i];
            QPointF b = poly[(i + 1) % count];
            QPointF candidate = closestPointOnSegment(target, a, b);
            qreal dist = QLineF(target, candidate).length();
            if (dist < minDist) {
                minDist = dist;
                bestPoint = candidate;
            }
        }
    }

    return bestPoint;
}

bool WalkboxHelper::isSegmentInsidePath(const QPainterPath &path, const QPointF &a, const QPointF &b)
{
    QLineF line(a, b);
    qreal len = line.length();
    if (len < 1.0) return true;

    int steps = qMax(4, static_cast<int>(len / 18.0));
    for (int i = 1; i < steps; ++i) {
        qreal t = static_cast<qreal>(i) / steps;
        QPointF pt = line.pointAt(t);
        if (!path.contains(pt)) {
            return false;
        }
    }
    return true;
}

QList<QPointF> WalkboxHelper::findPath(const QList<QPolygonF> &walkboxes,
                                       const QPointF &start,
                                       const QPointF &goal,
                                       int smoothIterations)
{
    QList<QPolygonF> merged = mergeWalkboxes(walkboxes, smoothIterations);
    if (merged.isEmpty()) return {goal};

    QPointF validGoal = clampToWalkboxes(walkboxes, goal, smoothIterations);

    QPainterPath fullPath;
    fullPath.setFillRule(Qt::WindingFill);
    for (const QPolygonF &p : merged) {
        fullPath.addPolygon(p);
        fullPath.closeSubpath();
    }

    // Se la linea retta non esce dalla walkbox, vai dritto alla meta
    if (isSegmentInsidePath(fullPath, start, validGoal)) {
        return {validGoal};
    }

    // Altrimenti costruisci un grafo di visibilità usando i vertici leggermente rientrati verso l'interno
    QList<QPointF> nodes;
    nodes << start;

    for (const QPolygonF &poly : merged) {
        int n = poly.size();
        for (int i = 0; i < n; ++i) {
            QPointF prev = poly[(i - 1 + n) % n];
            QPointF curr = poly[i];
            QPointF next = poly[(i + 1) % n];

            // Bisettrice per spostare il nodo leggermente dentro il poligono ed evitare incagli sul bordo
            QLineF l1(curr, prev);
            QLineF l2(curr, next);
            if (l1.length() > 0) l1.setLength(1.0);
            if (l2.length() > 0) l2.setLength(1.0);

            QPointF bisector = (l1.p2() - curr) + (l2.p2() - curr);
            QLineF bLine(QPointF(0, 0), bisector);
            if (bLine.length() > 1e-4) {
                bLine.setLength(10.0);
                QPointF innerPt = curr + bLine.p2();
                if (fullPath.contains(innerPt)) {
                    nodes << innerPt;
                } else {
                    QPointF outerPt = curr - bLine.p2();
                    if (fullPath.contains(outerPt)) nodes << outerPt;
                }
            }
        }
    }
    nodes << validGoal;

    int total = nodes.size();
    int goalIdx = total - 1;
    QVector<qreal> dist(total, std::numeric_limits<qreal>::max());
    QVector<int> parent(total, -1);
    QVector<bool> visited(total, false);
    dist[0] = 0.0;

    // Dijkstra semplice (pochi nodi, istantaneo)
    for (int step = 0; step < total; ++step) {
        int u = -1;
        qreal bestD = std::numeric_limits<qreal>::max();
        for (int i = 0; i < total; ++i) {
            if (!visited[i] && dist[i] < bestD) {
                bestD = dist[i];
                u = i;
            }
        }
        if (u == -1 || u == goalIdx) break;
        visited[u] = true;

        for (int v = 0; v < total; ++v) {
            if (visited[v] || u == v) continue;
            if (isSegmentInsidePath(fullPath, nodes[u], nodes[v])) {
                qreal d = dist[u] + QLineF(nodes[u], nodes[v]).length();
                if (d < dist[v]) {
                    dist[v] = d;
                    parent[v] = u;
                }
            }
        }
    }

    if (parent[goalIdx] == -1) {
        return {validGoal};
    }

    QList<QPointF> path;
    for (int cur = goalIdx; cur != -1 && cur != 0; cur = parent[cur]) {
        path.prepend(nodes[cur]);
    }
    return path.isEmpty() ? QList<QPointF>{validGoal} : path;
}

QPointF WalkboxHelper::closestPointOnSegment(const QPointF &p, const QPointF &a, const QPointF &b)
{
    QPointF ab = b - a;
    qreal abLenSq = ab.x() * ab.x() + ab.y() * ab.y();
    if (abLenSq < 1e-6) return a;

    qreal t = ((p.x() - a.x()) * ab.x() + (p.y() - a.y()) * ab.y()) / abLenSq;
    t = qBound(0.0, t, 1.0);
    return a + t * ab;
}
