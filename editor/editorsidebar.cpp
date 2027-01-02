#include "editorsidebar.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFrame>

EditorSidebar::EditorSidebar(QWidget *parent)
    : QDockWidget("Editor Scena (F12)", parent)
{
    setAllowedAreas(Qt::RightDockWidgetArea | Qt::LeftDockWidgetArea);
    setFeatures(QDockWidget::NoDockWidgetFeatures);
    setMinimumWidth(290);

    QWidget *container = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->setSpacing(8);

    // 1. Navigazione e creazione stanze
    QLabel *roomHeader = new QLabel("Stanza corrente:", container);
    roomHeader->setStyleSheet("font-weight: bold;");
    m_roomCombo = new QComboBox(container);
    connect(m_roomCombo, &QComboBox::activated, this, [this](int index) {
        QString selectedRoom = m_roomCombo->itemData(index).toString();
        if (!selectedRoom.isEmpty()) {
            emit roomSelected(selectedRoom);
        }
    });

    QHBoxLayout *roomBtnsRow = new QHBoxLayout();
    QPushButton *worldMapBtn = new QPushButton("Mappa...", container);
    worldMapBtn->setToolTip("Apri la Mappa delle Locazioni per creare e collegare le stanze");
    roomBtnsRow->addWidget(worldMapBtn);
    connect(worldMapBtn, &QPushButton::clicked, this, &EditorSidebar::openWorldMapRequested);

    QPushButton *newRoomBtn = new QPushButton("+ Nuova Stanza", container);
    QPushButton *bgRoomBtn = new QPushButton("Sfondo...", container);
    roomBtnsRow->addWidget(newRoomBtn);
    roomBtnsRow->addWidget(bgRoomBtn);

    connect(newRoomBtn, &QPushButton::clicked, this, &EditorSidebar::newRoomRequested);
    connect(bgRoomBtn, &QPushButton::clicked, this, &EditorSidebar::roomSettingsRequested);

    layout->addWidget(roomHeader);
    layout->addWidget(m_roomCombo);
    layout->addLayout(roomBtnsRow);

    // 2. Azioni di creazione nella stanza (Contesto Stanza)
    QGroupBox *createGroup = new QGroupBox("Aggiungi alla Stanza", container);
    QVBoxLayout *createLayout = new QVBoxLayout(createGroup);
    createLayout->setSpacing(4);

    QHBoxLayout *addHotspotsRow = new QHBoxLayout();
    QPushButton *addBtn = new QPushButton("+ Hotspot / Item", createGroup);
    QPushButton *addZoneBtn = new QPushButton("+ Zona Invisibile", createGroup);
    addHotspotsRow->addWidget(addBtn);
    addHotspotsRow->addWidget(addZoneBtn);

    QPushButton *addTextBtn = new QPushButton("+ Riquadro Testo / Link (T)", createGroup);

    createLayout->addLayout(addHotspotsRow);
    createLayout->addWidget(addTextBtn);
    /*QPushButton *walkboxBtn = new QPushButton("+ Walkbox / Area Camminabile", createGroup);
    createLayout->addWidget(walkboxBtn);*/
    QHBoxLayout *wbRow = new QHBoxLayout();
    QPushButton *walkboxBtn = new QPushButton("+ Walkbox", createGroup);
    walkboxBtn->setToolTip("Aggiunge un nuovo poligono walkbox (puoi unirne più di uno)");
    QLabel *smoothLbl = new QLabel("Curva:", createGroup);
    m_walkboxSmoothSpin = new QSpinBox(createGroup);
    m_walkboxSmoothSpin->setRange(0, 3);
    m_walkboxSmoothSpin->setToolTip("0 = spigoli vivi, 1..3 = percorsi curvi smussati");
    wbRow->addWidget(walkboxBtn, 1);
    wbRow->addWidget(smoothLbl);
    wbRow->addWidget(m_walkboxSmoothSpin);
    createLayout->addLayout(wbRow);

    connect(walkboxBtn, &QPushButton::clicked, this, &EditorSidebar::walkboxEditRequested);
    connect(m_walkboxSmoothSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &EditorSidebar::walkboxSmoothChanged);
    layout->addWidget(createGroup);

    connect(addBtn, &QPushButton::clicked, this, &EditorSidebar::addHotspotRequested);
    connect(addZoneBtn, &QPushButton::clicked, this, &EditorSidebar::addInvisibleZoneRequested);
    connect(addTextBtn, &QPushButton::clicked, this, &EditorSidebar::addTextBoxRequested);

    // 3. Lista oggetti nella scena
    QLabel *title = new QLabel("Elementi in scena:", container);
    title->setStyleSheet("font-weight: bold;");
    m_hotspotList = new QListWidget(container);
    layout->addWidget(title);
    layout->addWidget(m_hotspotList);

    // 4. Azioni Contestuali sull'elemento selezionato
    m_selectionGroup = new QGroupBox("Elemento Selezionato", container);
    m_selectionGroup->setEnabled(false);
    QVBoxLayout *selLayout = new QVBoxLayout(m_selectionGroup);
    selLayout->setSpacing(5);

    m_coordsLabel = new QLabel("Nessun oggetto selezionato", m_selectionGroup);
    m_coordsLabel->setWordWrap(true);
    selLayout->addWidget(m_coordsLabel);

    QPushButton *editPropsBtn = new QPushButton("Proprietà / Azioni...", m_selectionGroup);
    editPropsBtn->setStyleSheet("font-weight: bold;");
    selLayout->addWidget(editPropsBtn);

    QHBoxLayout *zRow = new QHBoxLayout();
    QPushButton *zUpBtn = new QPushButton("▲ Avanti", m_selectionGroup);
    QPushButton *zDownBtn = new QPushButton("▼ Indietro", m_selectionGroup);
    zRow->addWidget(zUpBtn);
    zRow->addWidget(zDownBtn);
    selLayout->addLayout(zRow);

    QHBoxLayout *objOpsRow = new QHBoxLayout();
    QPushButton *dupBtn = new QPushButton("Duplica", m_selectionGroup);
    QPushButton *removeBtn = new QPushButton("Elimina", m_selectionGroup);
    removeBtn->setStyleSheet("color: #d9534f;");
    objOpsRow->addWidget(dupBtn);
    objOpsRow->addWidget(removeBtn);
    selLayout->addLayout(objOpsRow);

    layout->addWidget(m_selectionGroup);

    connect(editPropsBtn, &QPushButton::clicked, this, [this]() {
        if (!m_currentSelectedId.isEmpty()) {
            emit hotspotEditRequested(m_currentSelectedId);
        }
    });
    connect(zUpBtn, &QPushButton::clicked, this, [this]() { emit zOrderChanged(1); });
    connect(zDownBtn, &QPushButton::clicked, this, [this]() { emit zOrderChanged(-1); });
    connect(dupBtn, &QPushButton::clicked, this, &EditorSidebar::duplicateSelectedRequested);
    connect(removeBtn, &QPushButton::clicked, this, &EditorSidebar::removeSelectedRequested);

    // 5. Database Globali & Salvataggio
    QFrame *line = new QFrame(container);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    layout->addWidget(line);

    QHBoxLayout *dbRow = new QHBoxLayout();
    QPushButton *itemsCatalogBtn = new QPushButton("Oggetti (items)", container);
    QPushButton *charsEditorBtn = new QPushButton("Dialoghi (chars)", container);
    dbRow->addWidget(itemsCatalogBtn);
    dbRow->addWidget(charsEditorBtn);
    layout->addLayout(dbRow);

    connect(itemsCatalogBtn, &QPushButton::clicked, this, &EditorSidebar::openItemsCatalogRequested);
    connect(charsEditorBtn, &QPushButton::clicked, this, &EditorSidebar::openCharactersEditorRequested);
    m_saveRoomBtn = new QPushButton("Salva Stanza su Disco (.toml)", container);
    m_saveRoomBtn->setCursor(Qt::PointingHandCursor);
    m_saveRoomBtn->setStyleSheet(R"(
        QPushButton { background-color: #2c6e49; color: white; font-weight: bold; padding: 8px; border-radius: 6px; border: 1px solid #3da35d; }
        QPushButton:hover { background-color: #358257; }
        QPushButton:pressed { background-color: #1e4d33; padding-top: 10px; padding-bottom: 6px; }
    )");
    connect(m_saveRoomBtn, &QPushButton::clicked, this, &EditorSidebar::saveRoomRequested);
    layout->addWidget(m_saveRoomBtn);

    connect(m_hotspotList, &QListWidget::itemClicked, this, [this](QListWidgetItem *listItem) {
        emit hotspotSelected(listItem->data(Qt::UserRole).toString());
    });

    connect(m_hotspotList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *listItem) {
        emit hotspotEditRequested(listItem->data(Qt::UserRole).toString());
    });



    setWidget(container);
}

void EditorSidebar::clearHotspots()
{
    m_hotspotList->clear();
    clearSelection();
}

void EditorSidebar::addHotspotEntry(const QString &id, const QString &name)
{
    QListWidgetItem *listEntry = new QListWidgetItem(id + " (" + name + ")");
    listEntry->setData(Qt::UserRole, id);
    m_hotspotList->addItem(listEntry);
}

void EditorSidebar::updateHotspotEntryLabel(const QString &id, const QString &name)
{
    for (int i = 0; i < m_hotspotList->count(); ++i) {
        if (m_hotspotList->item(i)->data(Qt::UserRole).toString() == id) {
            m_hotspotList->item(i)->setText(id + " (" + name + ")");
            break;
        }
    }
}

void EditorSidebar::removeHotspotEntry(const QString &id)
{
    for (int i = 0; i < m_hotspotList->count(); ++i) {
        if (m_hotspotList->item(i)->data(Qt::UserRole).toString() == id) {
            delete m_hotspotList->takeItem(i);
            break;
        }
    }
    if (m_currentSelectedId == id) {
        clearSelection();
    }
}

void EditorSidebar::selectHotspot(const QString &id, int x, int y, int z)
{
    m_currentSelectedId = id;
    m_selectionGroup->setEnabled(true);
    m_selectionGroup->setTitle("Selezionato: " + id);
    m_coordsLabel->setText(QString("Posizione: X = %1, Y = %2 | Z-Order = %3").arg(x).arg(y).arg(z));

    for (int i = 0; i < m_hotspotList->count(); ++i) {
        if (m_hotspotList->item(i)->data(Qt::UserRole).toString() == id) {
            m_hotspotList->setCurrentRow(i);
            break;
        }
    }
}

void EditorSidebar::clearSelection()
{
    m_currentSelectedId.clear();
    m_hotspotList->clearSelection();
    m_selectionGroup->setEnabled(false);
    m_selectionGroup->setTitle("Elemento Selezionato");
    m_coordsLabel->setText("Nessun oggetto selezionato");
}

void EditorSidebar::setInfoText(const QString &text)
{
    m_coordsLabel->setText(text);
}

void EditorSidebar::refreshRoomsList(const QStringList &roomIds, const QString &currentRoomId)
{
    m_roomCombo->blockSignals(true);
    m_roomCombo->clear();
    for (const QString &rId : roomIds) {
        m_roomCombo->addItem(rId, rId);
    }
    int idx = m_roomCombo->findData(currentRoomId);
    if (idx >= 0) m_roomCombo->setCurrentIndex(idx);
    m_roomCombo->blockSignals(false);
}
void EditorSidebar::setWalkboxSmooth(int smooth)
{
    if (!m_walkboxSmoothSpin) return;
    m_walkboxSmoothSpin->blockSignals(true);
    m_walkboxSmoothSpin->setValue(qBound(0, smooth, 3));
    m_walkboxSmoothSpin->blockSignals(false);
}

