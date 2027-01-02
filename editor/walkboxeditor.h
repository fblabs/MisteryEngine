#pragma once
#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsPathItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsEllipseItem>
#include <QPolygonF>
#include <QPointF>
#include <QList>

class WalkboxHandleItem;

class WalkboxEditor : public QObject {
    Q_OBJECT
public:
    explicit WalkboxEditor(QGraphicsScene *scene, QObject *parent = nullptr);
    ~WalkboxEditor() override;

    void setWalkboxes(const QList<QPolygonF> &polys, int smoothIterations = 0, const QPointF &playerStart = QPointF(-1, -1));
    void addWalkboxPolygon();
    void removeWalkboxPolygon(int polyIndex);
    void clearAllWalkboxes();
    void setSmoothIterations(int iterations);
    int smoothIterations() const { return m_smoothIterations; }

    void setVisible(bool visible);
    bool isVisible() const { return m_visible; }

    QList<QPolygonF> walkboxes() const { return m_polygons; }
    QPointF playerStart() const { return m_playerStart; }
    bool hasWalkboxes() const { return !m_polygons.isEmpty(); }
    int polygonVertexCount(int polyIndex) const {
        return (polyIndex >= 0 && polyIndex < m_polygons.size()) ? m_polygons[polyIndex].size() : 0;
    }

    void onVertexMoved(int polyIndex, int vertexIndex, const QPointF &newPos);
    void onVertexRemoveRequested(int polyIndex, int vertexIndex);
    void onPlayerStartMoved(const QPointF &newPos);
    void insertVertexAt(const QPointF &scenePos);

signals:
    void walkboxesChanged(const QList<QPolygonF> &newPolys, int smoothIterations);
    void playerStartChanged(const QPointF &newStart);
    void activePolygonChanged(int polyIndex);

private:
    void updateVisualShapes();
    void rebuildHandles();

    QGraphicsScene *m_scene = nullptr;
    QList<QPolygonF> m_polygons;
    int m_smoothIterations = 0;
    QPointF m_playerStart = QPointF(-1, -1);
    bool m_visible = false;

    QGraphicsPathItem *m_mergedPathItem = nullptr;
    QList<QGraphicsPolygonItem *> m_rawPolyItems;
    QList<WalkboxHandleItem *> m_handles;
    WalkboxHandleItem *m_startHandle = nullptr;
};
