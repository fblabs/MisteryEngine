#include "editorsidebar.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>

EditorSidebar::EditorSidebar(QWidget *parent)
    : QDockWidget("Editor Scena (F12)", parent)
{
    setAllowedAreas(Qt::RightDockWidgetArea | Qt::LeftDockWidgetArea);
    setFeatures(QDockWidget::NoDockWidgetFeatures);
    setMinimumWidth(280);

    QWidget *container = new QWidget(this);
    container->setStyleSheet("background-color: #16181d;");
    QVBoxLayout *layout = new QVBoxLayout(container);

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
    QPushButton *newRoomBtn = new QPushButton("+ Nuova Stanza", container);
    QPushButton *bgRoomBtn = new QPushButton("Sfondo...", container);
    roomBtnsRow->addWidget(newRoomBtn);
    roomBtnsRow->addWidget(bgRoomBtn);

    connect(newRoomBtn, &QPushButton::clicked, this, &EditorSidebar::newRoomRequested);
    connect(bgRoomBtn, &QPushButton::clicked, this, &EditorSidebar::roomSettingsRequested);

    layout->addWidget(roomHeader);
    layout->addWidget(m_roomCombo);
    layout->addLayout(roomBtnsRow);

    // 2. Lista oggetti e coordinate
    QLabel *title = new QLabel("Oggetti (doppio clic = proprietà):", container);
    title->setStyleSheet("font-weight: bold;");
    m_hotspotList = new QListWidget(container);
    m_coordsLabel = new QLabel("Seleziona o trascina un oggetto", container);
    m_coordsLabel->setStyleSheet("padding: 8px; background: #1e222a; border: 1px solid #3b4048; border-radius: 4px;");

    // 3. Azioni di creazione ed editor esterni
    QPushButton *addBtn = new QPushButton("+ Aggiungi Hotspot / Item", container);
    connect(addBtn, &QPushButton::clicked, this, &EditorSidebar::addHotspotRequested);

    QPushButton *addTextBtn = new QPushButton("+ Aggiungi Testo / Link (T)", container);
    connect(addTextBtn, &QPushButton::clicked, this, &EditorSidebar::addTextBoxRequested);

    QPushButton *itemsCatalogBtn = new QPushButton("Catalogo Oggetti (items.toml)", container);
    connect(itemsCatalogBtn, &QPushButton::clicked, this, &EditorSidebar::openItemsCatalogRequested);

    QPushButton *charsEditorBtn = new QPushButton("Personaggi e Dialoghi (characters.toml)", container);
    connect(charsEditorBtn, &QPushButton::clicked, this, &EditorSidebar::openCharactersEditorRequested);

    // 4. Controlli Z-Order
    QHBoxLayout *zRow = new QHBoxLayout();
    QPushButton *zUpBtn = new QPushButton("▲ Porta Avanti", container);
    QPushButton *zDownBtn = new QPushButton("▼ Porta Indietro", container);
    zRow->addWidget(zUpBtn);
    zRow->addWidget(zDownBtn);

    connect(zUpBtn, &QPushButton::clicked, this, [this]() { emit zOrderChanged(1); });
    connect(zDownBtn, &QPushButton::clicked, this, [this]() { emit zOrderChanged(-1); });

    // 5. Rimozione e Salvataggio
    QPushButton *removeBtn = new QPushButton("- Rimuovi selezionato", container);
    removeBtn->setStyleSheet("color: #e06c75;");
    connect(removeBtn, &QPushButton::clicked, this, &EditorSidebar::removeSelectedRequested);

    QPushButton *saveRoomBtn = new QPushButton("Salva Stanza su Disco (.toml)", container);
    saveRoomBtn->setStyleSheet("background-color: #2c4a3e; border-color: #98c379; font-weight: bold;");
    connect(saveRoomBtn, &QPushButton::clicked, this, &EditorSidebar::saveRoomRequested);

    connect(m_hotspotList, &QListWidget::itemClicked, this, [this](QListWidgetItem *listItem) {
        emit hotspotSelected(listItem->data(Qt::UserRole).toString());
    });

    connect(m_hotspotList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *listItem) {
        emit hotspotEditRequested(listItem->data(Qt::UserRole).toString());
    });

    layout->addWidget(title);
    layout->addWidget(m_hotspotList);
    layout->addWidget(m_coordsLabel);
    layout->addWidget(addBtn);
    layout->addWidget(addTextBtn);
    layout->addWidget(itemsCatalogBtn);
    layout->addWidget(charsEditorBtn);
    layout->addLayout(zRow);
    layout->addWidget(removeBtn);
    layout->addWidget(saveRoomBtn);

    setWidget(container);
}

void EditorSidebar::clearHotspots()
{
    m_hotspotList->clear();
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
}

void EditorSidebar::selectHotspot(const QString &id, int x, int y, int z)
{
    m_coordsLabel->setText(QString("%1\nx = %2, y = %3, z = %4").arg(id).arg(x).arg(y).arg(z));
    for (int i = 0; i < m_hotspotList->count(); ++i) {
        if (m_hotspotList->item(i)->data(Qt::UserRole).toString() == id) {
            m_hotspotList->setCurrentRow(i);
            break;
        }
    }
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
