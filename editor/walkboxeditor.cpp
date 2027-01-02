#include "walkboxeditor.h"
#include "walkboxhelper.h"
#include <QBrush>
#include <QPen>
#include <QGraphicsSceneMouseEvent>
#include <QLineF>
#include <QCursor>
#include <QMenu>

class WalkboxHandleItem : public QGraphicsEllipseItem {
public:
    WalkboxHandleItem(WalkboxEditor *editor, int polyIdx, int vertIdx, bool isStartHandle = false)
        : QGraphicsEllipseItem(-9, -9, 18, 18)
        , m_editor(editor)
        , m_polyIdx(polyIdx)
        , m_vertIdx(vertIdx)
        , m_isStart(isStartHandle)
    {
        setFlag(QGraphicsItem::ItemIsMovable, true);
        setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
        setZValue(55000);
        setCursor(QCursor(Qt::SizeAllCursor));

        if (m_isStart) {
            setBrush(QBrush(QColor("#98c379")));
            setPen(QPen(QColor("#16181d"), 2));
            setToolTip("Punto di partenza giocatore (PlayerStart) - Trascina");
        } else {
            setBrush(QBrush(QColor("#61afef")));
            setPen(QPen(QColor("#ffffff"), 2));
            setToolTip(QString("Walkbox #%1 - Vertice #%2 (Trascina | Tasto destro = Opzioni)")
                           .arg(polyIdx + 1).arg(vertIdx + 1));
        }
    }

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override {
        if (change == ItemPositionChange && scene()) {
            QPointF p = value.toPointF();
            p.setX(qBound(0.0, p.x(), 1920.0));
            p.setY(qBound(0.0, p.y(), 1080.0));
            if (m_isStart) {
                m_editor->onPlayerStartMoved(p);
            } else {
                emit m_editor->activePolygonChanged(m_polyIdx);
                m_editor->onVertexMoved(m_polyIdx, m_vertIdx, p);
            }
            return p;
        }
        return QGraphicsEllipseItem::itemChange(change, value);
    }

    void mousePressEvent(QGraphicsSceneMouseEvent *event) override {
        if (!m_isStart) {
            emit m_editor->activePolygonChanged(m_polyIdx);
            if (event->button() == Qt::RightButton) {
                QMenu menu;
                QAction *delVertAct = menu.addAction("Elimina questo vertice");
                delVertAct->setEnabled(m_editor->polygonVertexCount(m_polyIdx) > 3);

                QAction *delPolyAct = menu.addAction(QString("Elimina intera Walkbox #%1").arg(m_polyIdx + 1));

                QAction *chosen = menu.exec(event->screenPos());
                if (chosen == delVertAct) {
                    m_editor->onVertexRemoveRequested(m_polyIdx, m_vertIdx);
                } else if (chosen == delPolyAct) {
                    m_editor->removeWalkboxPolygon(m_polyIdx);
                }
                event->accept();
                return;
            }
        }
        QGraphicsEllipseItem::mousePressEvent(event);
    }

private:
    WalkboxEditor *m_editor;
    int m_polyIdx;
    int m_vertIdx;
    bool m_isStart;
};

WalkboxEditor::WalkboxEditor(QGraphicsScene *scene, QObject *parent)
    : QObject(parent)
    , m_scene(scene)
{
}

WalkboxEditor::~WalkboxEditor()
{
    for (auto *h : m_handles) {
        if (h && h->scene() == m_scene) {
            m_scene->removeItem(h);
            delete h;
        }
    }
    if (m_startHandle && m_startHandle->scene() == m_scene) {
        m_scene->removeItem(m_startHandle);
        delete m_startHandle;
    }
}

void WalkboxEditor::setWalkboxes(const QList<QPolygonF> &polys, int smoothIterations, const QPointF &playerStart)
{
    m_polygons = polys;
    m_smoothIterations = qBound(0, smoothIterations, 3);
    m_playerStart = playerStart;

    // m_scene->clear() li ha già distrutti se chiamato da loadRoom: azzeriamo solo i puntatori
    m_handles.clear();
    m_rawPolyItems.clear();
    m_mergedPathItem = nullptr;
    m_startHandle = nullptr;

    if (!m_scene) return;

    m_mergedPathItem = m_scene->addPath(QPainterPath(), QPen(QColor("#61afef"), 3), QBrush(QColor(97, 175, 239, 55)));
    m_mergedPathItem->setZValue(54000);
    m_mergedPathItem->setVisible(m_visible && !m_polygons.isEmpty());

    updateVisualShapes();
    rebuildHandles();
}


void WalkboxEditor::addWalkboxPolygon()
{
    int offset = m_polygons.size() * 45;
    QPolygonF def;
    def << QPointF(300 + offset, 700 - offset)
        << QPointF(950 + offset, 700 - offset)
        << QPointF(1020 + offset, 960 - offset)
        << QPointF(240 + offset, 960 - offset);

    m_polygons.append(def);
    if (m_playerStart.x() < 0) m_playerStart = QPointF(620, 830);

    setVisible(true);
    updateVisualShapes();
    rebuildHandles();
    emit walkboxesChanged(m_polygons, m_smoothIterations);
    emit activePolygonChanged(m_polygons.size() - 1);
    emit playerStartChanged(m_playerStart);
}

void WalkboxEditor::removeWalkboxPolygon(int polyIndex)
{
    if (polyIndex < 0 || polyIndex >= m_polygons.size()) return;
    m_polygons.removeAt(polyIndex);
    updateVisualShapes();
    rebuildHandles();
    emit walkboxesChanged(m_polygons, m_smoothIterations);
}

void WalkboxEditor::clearAllWalkboxes()
{
    m_polygons.clear();
    updateVisualShapes();
    rebuildHandles();
    emit walkboxesChanged(m_polygons, m_smoothIterations);
}

void WalkboxEditor::setSmoothIterations(int iterations)
{
    m_smoothIterations = qBound(0, iterations, 3);
    updateVisualShapes();
    emit walkboxesChanged(m_polygons, m_smoothIterations);
}

void WalkboxEditor::setVisible(bool visible)
{
    m_visible = visible;
    bool showPoly = m_visible && !m_polygons.isEmpty();
    if (m_mergedPathItem) m_mergedPathItem->setVisible(showPoly);
    for (auto *rp : m_rawPolyItems) {
        if (rp) rp->setVisible(showPoly);
    }
    for (auto *h : m_handles) {
        if (h) h->setVisible(showPoly);
    }
    if (m_startHandle) m_startHandle->setVisible(m_visible && m_playerStart.x() >= 0);
}

void WalkboxEditor::updateVisualShapes()
{
    QList<QPolygonF> merged = WalkboxHelper::mergeWalkboxes(m_polygons, m_smoothIterations);
    QPainterPath path;
    path.setFillRule(Qt::WindingFill);
    for (const QPolygonF &p : merged) {
        path.addPolygon(p);
        path.closeSubpath();
    }
    if (m_mergedPathItem) {
        m_mergedPathItem->setPath(path);
        m_mergedPathItem->setVisible(m_visible && !m_polygons.isEmpty());
    }

    while (m_rawPolyItems.size() > m_polygons.size()) {
        auto *item = m_rawPolyItems.takeLast();
        if (item && item->scene() == m_scene) {
            m_scene->removeItem(item);
            delete item;
        }
    }
    while (m_rawPolyItems.size() < m_polygons.size()) {
        auto *item = m_scene->addPolygon(QPolygonF(), QPen(QColor("#e5c07b"), 1, Qt::DashLine), Qt::NoBrush);
        item->setZValue(54100);
        m_rawPolyItems.append(item);
    }
    for (int i = 0; i < m_polygons.size(); ++i) {
        m_rawPolyItems[i]->setPolygon(m_polygons[i]);
        m_rawPolyItems[i]->setVisible(m_visible);
    }
}

void WalkboxEditor::rebuildHandles()
{
    for (auto *h : m_handles) {
        if (h && h->scene() == m_scene) {
            m_scene->removeItem(h);
            delete h;
        }
    }
    m_handles.clear();

    for (int pIdx = 0; pIdx < m_polygons.size(); ++pIdx) {
        const QPolygonF &poly = m_polygons[pIdx];
        for (int vIdx = 0; vIdx < poly.size(); ++vIdx) {
            auto *h = new WalkboxHandleItem(this, pIdx, vIdx, false);
            h->setPos(poly[vIdx]);
            h->setVisible(m_visible);
            m_scene->addItem(h);
            m_handles.append(h);
        }
    }

    if (m_startHandle) {
        if (m_startHandle->scene() == m_scene) {
            m_scene->removeItem(m_startHandle);
            delete m_startHandle;
        }
        m_startHandle = nullptr;
    }

    if (m_playerStart.x() >= 0 && m_playerStart.y() >= 0) {
        m_startHandle = new WalkboxHandleItem(this, -1, -1, true);
        m_startHandle->setPos(m_playerStart);
        m_startHandle->setVisible(m_visible);
        m_scene->addItem(m_startHandle);
    }
}

void WalkboxEditor::onVertexMoved(int polyIndex, int vertexIndex, const QPointF &newPos)
{
    if (polyIndex < 0 || polyIndex >= m_polygons.size()) return;
    if (vertexIndex < 0 || vertexIndex >= m_polygons[polyIndex].size()) return;
    m_polygons[polyIndex][vertexIndex] = newPos;
    updateVisualShapes();
    emit walkboxesChanged(m_polygons, m_smoothIterations);
}

void WalkboxEditor::onVertexRemoveRequested(int polyIndex, int vertexIndex)
{
    if (polyIndex < 0 || polyIndex >= m_polygons.size()) return;
    if (m_polygons[polyIndex].size() <= 3) {
        removeWalkboxPolygon(polyIndex);
        return;
    }
    m_polygons[polyIndex].remove(vertexIndex);
    updateVisualShapes();
    rebuildHandles();
    emit walkboxesChanged(m_polygons, m_smoothIterations);
}

void WalkboxEditor::onPlayerStartMoved(const QPointF &newPos)
{
    m_playerStart = newPos;
    emit playerStartChanged(m_playerStart);
}

void WalkboxEditor::insertVertexAt(const QPointF &scenePos)
{
    if (m_polygons.isEmpty()) return;
    int bestPoly = 0;
    int bestEdge = 0;
    qreal bestDist = 1e18;

    for (int pIdx = 0; pIdx < m_polygons.size(); ++pIdx) {
        const QPolygonF &poly = m_polygons[pIdx];
        for (int i = 0; i < poly.size(); ++i) {
            QPointF a = poly[i];
            QPointF b = poly[(i + 1) % poly.size()];
            QPointF ab = b - a;
            qreal abLenSq = ab.x() * ab.x() + ab.y() * ab.y();
            qreal t = (abLenSq > 0.0) ? qBound(0.0, QPointF::dotProduct(scenePos - a, ab) / abLenSq, 1.0) : 0.0;
            QPointF proj = a + t * ab;
            qreal dist = QLineF(scenePos, proj).length();
            if (dist < bestDist) {
                bestDist = dist;
                bestPoly = pIdx;
                bestEdge = i + 1;
            }
        }
    }

    m_polygons[bestPoly].insert(bestEdge, scenePos);
    updateVisualShapes();
    rebuildHandles();
    emit walkboxesChanged(m_polygons, m_smoothIterations);
}
