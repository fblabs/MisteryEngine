#include "worldmapdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QGraphicsRectItem>
#include <QGraphicsLineItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsSceneMouseEvent>
#include <QMouseEvent>
#include <QFormLayout>
#include <QComboBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QDirIterator>
#include <QFont>
#include <QPen>
#include <QBrush>
#include <QtMath>

static constexpr int GRID_X = 240;
static constexpr int GRID_Y = 160;
static constexpr int NODE_W = 180;
static constexpr int NODE_H = 95;

class MapGraphicsView : public QGraphicsView {
public:
    MapGraphicsView(QGraphicsScene *scene, WorldMapDialog *dlg)
        : QGraphicsView(scene, dlg), m_dlg(dlg)
    {
        setRenderHint(QPainter::Antialiasing);
        setDragMode(QGraphicsView::ScrollHandDrag);
        setBackgroundBrush(QBrush(QColor("#16181d")));
    }

protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override {
        QPointF sp = mapToScene(event->pos());
        if (!scene()->itemAt(sp, transform())) {
            m_dlg->onEmptyCellDoubleClicked(sp);
            event->accept();
            return;
        }
        QGraphicsView::mouseDoubleClickEvent(event);
    }

private:
    WorldMapDialog *m_dlg;
};

class RoomNodeItem : public QGraphicsRectItem {
public:
    RoomNodeItem(WorldMapDialog *dlg, const QString &roomId, const QString &title, bool isCurrent)
        : QGraphicsRectItem(0, 0, NODE_W, NODE_H)
        , m_dlg(dlg)
        , m_roomId(roomId)
    {
        setFlag(QGraphicsItem::ItemIsMovable, true);
        setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
        setZValue(10);
        setCursor(Qt::OpenHandCursor);

        setBrush(QBrush(isCurrent ? QColor("#2c384a") : QColor("#252932")));
        setPen(QPen(isCurrent ? QColor("#98c379") : QColor("#e5c07b"), isCurrent ? 3 : 2));

        auto *titleTxt = new QGraphicsTextItem(this);
        titleTxt->setDefaultTextColor(QColor("#ffffff"));
        titleTxt->setFont(QFont("Noto Sans", 10, QFont::Bold));
        titleTxt->setTextWidth(NODE_W - 14);
        titleTxt->setPlainText(title);
        titleTxt->setPos(7, 8);

        auto *idTxt = new QGraphicsTextItem(this);
        idTxt->setDefaultTextColor(QColor("#abb2bf"));
        idTxt->setFont(QFont("Noto Sans", 8));
        idTxt->setPlainText("[" + roomId + "]");
        idTxt->setPos(7, NODE_H - 26);
    }

    QPointF centerPoint() const {
        return pos() + QPointF(NODE_W / 2.0, NODE_H / 2.0);
    }

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override {
        if (change == ItemPositionChange && scene()) {
            QPointF p = value.toPointF();
            qreal sx = qRound(p.x() / 40.0) * 40.0;
            qreal sy = qRound(p.y() / 40.0) * 40.0;
            QPointF snapped(sx, sy);
            m_dlg->onNodeMoved(m_roomId, snapped);
            return snapped;
        }
        return QGraphicsRectItem::itemChange(change, value);
    }

    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override {
        m_dlg->onNodeDoubleClicked(m_roomId);
        event->accept();
    }

private:
    WorldMapDialog *m_dlg;
    QString m_roomId;
};

WorldMapDialog::WorldMapDialog(const StoryLoader &loader, const QString &currentRoomId, QWidget *parent)
    : QDialog(parent)
    , m_loader(loader)
    , m_currentRoomId(currentRoomId)
{
    setWindowTitle("Mappa delle Locazioni (World Map Editor)");
    if (parent) setStyleSheet(parent->styleSheet());
    resize(1020, 680);

    QVBoxLayout *mainLay = new QVBoxLayout(this);

    QHBoxLayout *topBar = new QHBoxLayout();
    QLabel *hint = new QLabel("Trascina le locazioni | Doppio clic su cella vuota = Nuova Locazione | Doppio clic su locazione = Apri in F12", this);
    hint->setStyleSheet("color: #abb2bf;");

    QPushButton *newLocBtn = new QPushButton("+ Nuova Locazione...", this);
    QPushButton *connectBtn = new QPushButton("Collega 2 Locazioni (Porta/Varco)...", this);
    connectBtn->setStyleSheet("font-weight: bold; color: #e5c07b;");
    QPushButton *disconnectBtn = new QPushButton("Scollega...", this);
    topBar->addWidget(disconnectBtn);
    connect(disconnectBtn, &QPushButton::clicked, this, [this]() {
        QStringList rooms = m_nodeItems.keys();
        rooms.sort();
        if (rooms.size() < 2) return;

        QDialog dlg(this);
        dlg.setWindowTitle("Scollega Locazioni");
        dlg.setStyleSheet(this->styleSheet());
        QFormLayout form(&dlg);

        QComboBox *fromCombo = new QComboBox(&dlg);
        QComboBox *toCombo = new QComboBox(&dlg);
        fromCombo->addItems(rooms);
        toCombo->addItems(rooms);

        QCheckBox *twoWay = new QCheckBox("Rimuovi anche il ritorno inverso", &dlg);
        twoWay->setChecked(true);

        form.addRow("Da:", fromCombo);
        form.addRow("A:", toCombo);
        form.addRow("", twoWay);

        QDialogButtonBox btns(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        form.addRow(&btns);
        connect(&btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        connect(&btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

        if (dlg.exec() == QDialog::Accepted && fromCombo->currentText() != toCombo->currentText()) {
            m_loader.removeConnectionBetweenRooms(fromCombo->currentText(), toCombo->currentText(), twoWay->isChecked());
            rebuildMap();
        }
    });


    topBar->addWidget(hint, 1);
    topBar->addWidget(newLocBtn);
    topBar->addWidget(connectBtn);
    mainLay->addLayout(topBar);

    m_scene = new QGraphicsScene(-1500, -1500, 3000, 3000, this);
    m_view = new MapGraphicsView(m_scene, this);
    mainLay->addWidget(m_view, 1);

    QDialogButtonBox *closeBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(closeBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLay->addWidget(closeBox);

    connect(newLocBtn, &QPushButton::clicked, this, [this]() {
        onEmptyCellDoubleClicked(QPointF(0, 0));
    });
    connect(connectBtn, &QPushButton::clicked, this, [this]() {
        openConnectRoomsDialog(m_currentRoomId);
    });

    m_mapData = m_loader.loadWorldMap();
    rebuildMap();
}

void WorldMapDialog::rebuildMap()
{
    m_scene->clear();
    m_nodeItems.clear();

    QPen gridPen(QColor("#232730"), 1);
    for (int x = -1400; x <= 1400; x += 80) m_scene->addLine(x, -1400, x, 1400, gridPen);
    for (int y = -1400; y <= 1400; y += 80) m_scene->addLine(-1400, y, 1400, y, gridPen);

    QString baseRoomsPath = m_loader.sourceStoryPath() + "/rooms";
    QDir rootDir(baseRoomsPath);
    QStringList roomIds;

    QDirIterator it(baseRoomsPath, QStringList() << "*.toml", QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QString relPath = rootDir.relativeFilePath(it.next());
        roomIds.append(relPath.left(relPath.length() - 5));
    }
    roomIds.sort();

    QJsonObject savedNodes = m_mapData["nodes"].toObject();
    int autoCol = 0, autoRow = 0;

    for (const QString &rId : roomIds) {
        QJsonObject rData = m_loader.loadRoom(rId);
        QString title = rData["title"].toString(rId);

        QPointF pos;
        if (savedNodes.contains(rId)) {
            QJsonObject pObj = savedNodes[rId].toObject();
            pos = QPointF(pObj["x"].toDouble(), pObj["y"].toDouble());
        } else {
            pos = QPointF(-360 + autoCol * GRID_X, -200 + autoRow * GRID_Y);
            if (++autoCol >= 4) { autoCol = 0; autoRow++; }
            QJsonObject newPosObj;
            newPosObj["x"] = pos.x();
            newPosObj["y"] = pos.y();
            savedNodes[rId] = newPosObj;
        }

        auto *node = new RoomNodeItem(this, rId, title, rId == m_currentRoomId);
        node->setPos(pos);
        m_scene->addItem(node);
        m_nodeItems[rId] = node;
    }

    m_mapData["nodes"] = savedNodes;
    saveNodePositions();

    for (const QString &fromId : roomIds) {
        if (!m_nodeItems.contains(fromId)) continue;
        QJsonObject rData = m_loader.loadRoom(fromId);
        QPointF p1 = m_nodeItems[fromId]->centerPoint();

        for (const QJsonValue &hVal : rData["hotspots"].toArray()) {
            QString targetId = hVal.toObject()["targetRoom"].toString();
            if (!targetId.isEmpty() && m_nodeItems.contains(targetId)) {
                QPointF p2 = m_nodeItems[targetId]->centerPoint();
                QLineF line(p1, p2);
                auto *lineItem = m_scene->addLine(line, QPen(QColor("#61afef"), 2));
                lineItem->setZValue(2);

                QPointF mid = line.pointAt(0.55);
                double angle = std::atan2(-line.dy(), line.dx());
                QPolygonF arrow;
                arrow << mid
                      << mid - QPointF(std::cos(angle - M_PI / 6) * 12, -std::sin(angle - M_PI / 6) * 12)
                      << mid - QPointF(std::cos(angle + M_PI / 6) * 12, -std::sin(angle + M_PI / 6) * 12);
                auto *arrowItem = m_scene->addPolygon(arrow, QPen(Qt::NoPen), QBrush(QColor("#61afef")));
                arrowItem->setZValue(3);
            }
        }
    }
}
void WorldMapDialog::onNodeMoved(const QString &roomId, const QPointF &newPos)
{
    QJsonObject nodes = m_mapData["nodes"].toObject();
    QJsonObject pObj;
    pObj["x"] = static_cast<int>(newPos.x());
    pObj["y"] = static_cast<int>(newPos.y());
    nodes[roomId] = pObj;
    m_mapData["nodes"] = nodes;
    saveNodePositions();
}

void WorldMapDialog::saveNodePositions()
{
    m_loader.saveWorldMap(m_mapData);
}

void WorldMapDialog::onNodeDoubleClicked(const QString &roomId)
{
    m_roomToOpen = roomId;
    accept();
}

void WorldMapDialog::onEmptyCellDoubleClicked(const QPointF &scenePos)
{
    QDialog dlg(this);
    dlg.setWindowTitle("Crea Nuova Locazione sulla Mappa");
    dlg.setStyleSheet(this->styleSheet());
    dlg.setMinimumWidth(360);

    QFormLayout form(&dlg);
    QLineEdit *idEdit = new QLineEdit(&dlg);
    idEdit->setPlaceholderText("es. giardino_nord");
    QLineEdit *titleEdit = new QLineEdit(&dlg);
    titleEdit->setPlaceholderText("es. Giardino Settentrionale");

    form.addRow("ID Locazione:", idEdit);
    form.addRow("Titolo:", titleEdit);

    QDialogButtonBox btns(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&btns);
    connect(&btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(&btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        QString newId = idEdit->text().trimmed().replace(" ", "_");
        if (newId.isEmpty()) return;
        QString title = titleEdit->text().trimmed().isEmpty() ? newId : titleEdit->text().trimmed();

        if (m_loader.createOrUpdateRoomMetadata(newId, title, "", "#21252b", true)) {
            QJsonObject nodes = m_mapData["nodes"].toObject();
            QJsonObject pObj;
            pObj["x"] = qRound(scenePos.x() / 40.0) * 40;
            pObj["y"] = qRound(scenePos.y() / 40.0) * 40;
            nodes[newId] = pObj;
            m_mapData["nodes"] = nodes;
            saveNodePositions();
            rebuildMap();
        }
    }
}

void WorldMapDialog::openConnectRoomsDialog(const QString &preselectedFrom)
{
    QStringList rooms = m_nodeItems.keys();
    rooms.sort();
    if (rooms.size() < 2) return;

    QDialog dlg(this);
    dlg.setWindowTitle("Collega Locazioni con Varchi Direzionali");
    dlg.setStyleSheet(this->styleSheet());
    dlg.setMinimumWidth(420);

    QFormLayout form(&dlg);
    QComboBox *fromCombo = new QComboBox(&dlg);
    QComboBox *toCombo = new QComboBox(&dlg);
    fromCombo->addItems(rooms);
    toCombo->addItems(rooms);

    int fromIdx = fromCombo->findText(preselectedFrom);
    if (fromIdx >= 0) fromCombo->setCurrentIndex(fromIdx);
    if (toCombo->currentIndex() == fromCombo->currentIndex() && rooms.size() > 1) {
        toCombo->setCurrentIndex((fromCombo->currentIndex() + 1) % rooms.size());
    }

    QComboBox *dirCombo = new QComboBox(&dlg);
    dirCombo->addItem("Est (Destra dello schermo ->)", "est");
    dirCombo->addItem("Ovest (<- Sinistra dello schermo)", "ovest");
    dirCombo->addItem("Nord (Alto dello schermo ↑)", "nord");
    dirCombo->addItem("Sud (Basso dello schermo ↓)", "sud");

    QCheckBox *twoWayCheck = new QCheckBox("Crea anche il varco di ritorno nella locazione di arrivo", &dlg);
    twoWayCheck->setChecked(true);

    form.addRow("Dalla locazione:", fromCombo);
    form.addRow("Alla locazione:", toCombo);
    form.addRow("Direzione uscita:", dirCombo);
    form.addRow("", twoWayCheck);

    QDialogButtonBox btns(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&btns);
    connect(&btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(&btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        QString fromId = fromCombo->currentText();
        QString toId = toCombo->currentText();
        if (fromId == toId) return;

        QString dir = dirCombo->currentData().toString();
        m_loader.addDirectionalExitToRoom(fromId, toId, dir);

        if (twoWayCheck->isChecked()) {
            QString revDir = "ovest";
            if (dir == "ovest") revDir = "est";
            else if (dir == "nord") revDir = "sud";
            else if (dir == "sud") revDir = "nord";
            m_loader.addDirectionalExitToRoom(toId, fromId, revDir);
        }

        rebuildMap();
    }
}

