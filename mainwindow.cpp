#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "hotspotitem.h"
#ifdef MISTERY_EDITOR
#include "editorsidebar.h"
#include "walkboxeditor.h"
#include "hotspotpropertiesdialog.h"
#include "itemscatalogdialog.h"
#include "characterseditordialog.h"
#endif
#include <QGuiApplication>
#include <QStyleHints>
#include <QBrush>
#include <QPen>
#include <QListWidgetItem>
#include <QTimer>
#include <QJsonArray>
#include <QJsonObject>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QPushButton>
#include <QCursor>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QTextStream>
#include <QSet>
#include <QInputDialog>
#include <QMouseEvent>
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QFontComboBox>
#include <QSpinBox>
#include <QTextEdit>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QSettings>
#include <QColorDialog>
#include <QProcess>
#include <QKeySequenceEdit>
#include <QLineF>
#include "worldmapdialog.h"



MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_loader("nuovo_caso")
{
    ui->setupUi(this);
    setupTheme();
    setupMenu();
    loadKeyBindings();
    qApp->installEventFilter(this);
#ifdef MISTERY_EDITOR
    setupEditorDock();
#endif

    m_tempPanel = new QWidget(this);
    m_tempPanel->setFixedWidth(95);
    m_tempPanel->setStyleSheet("background-color: palette(base); border: 1px solid palette(mid);");
    QVBoxLayout *tempLayout = new QVBoxLayout(m_tempPanel);

    QLabel *tempTitle = new QLabel("Calore", m_tempPanel);
    tempTitle->setAlignment(Qt::AlignCenter);
    tempTitle->setStyleSheet("font-weight: bold; color: #e5c07b; border: none;");

    m_tempBar = new QProgressBar(m_tempPanel);
    m_tempBar->setOrientation(Qt::Vertical);
    m_tempBar->setRange(20, 100);
    m_tempBar->setValue(20);
    m_tempBar->setTextVisible(false);
    m_tempBar->setStyleSheet(R"(
        QProgressBar { background-color: #101216; border: 1px solid #3e4451; border-radius: 6px; width: 24px; }
        QProgressBar::chunk { background: qlineargradient(x1:0, y1:1, x2:0, y2:0, stop:0 #61afef, stop:0.5 #e5c07b, stop:1 #e06c75); border-radius: 4px; }
    )");

    m_tempLabel = new QLabel("20 °C", m_tempPanel);
    m_tempLabel->setAlignment(Qt::AlignCenter);
    m_tempLabel->setStyleSheet("font-weight: bold; color: #f0f0f0; border: none;");

    tempLayout->addWidget(tempTitle);
    tempLayout->addWidget(m_tempBar, 1, Qt::AlignHCenter);
    tempLayout->addWidget(m_tempLabel);
    m_tempPanel->hide();

    QHBoxLayout *sceneRow = new QHBoxLayout();
    ui->verticalLayout->removeWidget(ui->graphicsView);
    sceneRow->addWidget(ui->graphicsView, 1);
    sceneRow->addWidget(m_tempPanel);
    ui->verticalLayout->insertLayout(0, sceneRow);
    m_boilTimer = new QTimer(this);
    m_boilTimer->setInterval(300);
    connect(m_boilTimer, &QTimer::timeout, this, [this]() {
        m_currentTemp += 4;
        if (m_currentTemp > 100) m_currentTemp = 100;

        m_tempBar->setValue(m_currentTemp);
        m_tempLabel->setText(QString("%1 °C").arg(m_currentTemp));

        if (m_currentTemp >= 100) {
            m_boilTimer->stop();
            m_tempLabel->setText("100 °C\nBOLLENTE!");
            m_tempLabel->setStyleSheet("font-weight: bold; color: #e06c75; border: none;");

            QString finishFlag = m_activeBoilObj["boilFlag"].toString("acqua_bollente");
            m_state.setFlag(finishFlag);

            QString reward = m_activeBoilObj["boilRewardItem"].toString();
            if (!reward.isEmpty()) grantItem(reward);

            ui->dialogueLabel->setText(
                m_activeBoilObj["dialogueBoiled"].toString("L'acqua nel secchio ha raggiunto l'ebollizione (100 °C)!")
                );

            if (m_activeBoilObj["refreshOnBoil"].toBool(false)) {
                QTimer::singleShot(400, this, [this]() { loadRoom(m_state.currentRoom()); });
            }
        }
    });

    m_modeBadge = new QLabel(this);
    m_modeBadge->setStyleSheet("background-color: #e5c07b; color: #16181d; font-weight: bold; padding: 2px 10px; border-radius: 4px; margin-right: 6px;");
    m_modeBadge->setText("MODALITA EDIT (F12)");
    m_modeBadge->hide();
    statusBar()->addPermanentWidget(m_modeBadge);
#ifdef MISTERY_EDITOR
#ifdef APP_VERSION_STR
    QLabel *verLabel = new QLabel(QString("v %1").arg(QStringLiteral(APP_VERSION_STR)), this);
    verLabel->setStyleSheet("color: #abb2bf; padding: 2px 8px; font-weight: bold;");
    statusBar()->addPermanentWidget(verLabel);
#endif
#endif


    m_choicesLayout = new QVBoxLayout();
    ui->verticalLayout->insertLayout(2, m_choicesLayout);

    m_scene = new QGraphicsScene(0, 0, 1920, 1080, this);
    ui->graphicsView->setScene(m_scene);
    ui->graphicsView->viewport()->setMouseTracking(true);
    ui->graphicsView->viewport()->installEventFilter(this);

#ifdef MISTERY_EDITOR
    m_walkboxEditor = new WalkboxEditor(m_scene, this);
    connect(m_walkboxEditor, &WalkboxEditor::walkboxesChanged, this, [this](const QList<QPolygonF> &polys, int smooth) {
        m_currentWalkboxes = polys;
        m_walkboxSmooth = smooth;
    });
    connect(m_walkboxEditor, &WalkboxEditor::playerStartChanged, this, [this](const QPointF &pos) {
        if (m_player) {
            m_player->setPos(pos);
            m_player->setZValue(pos.y());
        }
    });
#endif


    connect(ui->inventoryList, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        m_selectedItemId = item->data(Qt::UserRole).toString();
        QString desc = m_itemsData[m_selectedItemId].toObject()["description"].toString();
        QString msg = "<b>" + item->text() + ":</b> " + (desc.isEmpty() ? "Oggetto selezionato." : desc);
        ui->dialogueLabel->setText(msg);
    });

    ui->inventoryList->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->inventoryList, &QListWidget::customContextMenuRequested, this, &MainWindow::onInventoryContextMenu);

#ifdef MISTERY_STANDALONE_STORY
    startStory(QStringLiteral(MISTERY_STANDALONE_STORY));
#else
    QSettings settings("MisteryEngine", "EditorConfig");
    QString lastStory = settings.value("lastStory", "nuovo_caso").toString();
    startStory(lastStory);
#endif
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    QTimer::singleShot(0, this, [this]() {
        if (m_scene) ui->graphicsView->fitInView(m_scene->sceneRect(), Qt::IgnoreAspectRatio);
    });
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    QTimer::singleShot(50, this, [this]() {
        if (m_scene) ui->graphicsView->fitInView(m_scene->sceneRect(), Qt::IgnoreAspectRatio);
    });
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
#ifdef MISTERY_EDITOR
    if (event->key() == Qt::Key_F12) {
        m_devMode = !m_devMode;
        m_modeBadge->setVisible(m_devMode);
        if (m_editorSidebar) m_editorSidebar->setVisible(m_devMode);
        if (m_walkboxEditor) m_walkboxEditor->setVisible(m_devMode);

        for (HotspotItem *item : m_hotspotItemsMap) item->setEditMode(m_devMode);
        for (QGraphicsRectItem *rect : m_devOutlinesMap) rect->setVisible(m_devMode);
        for (auto it = m_textItemsMap.begin(); it != m_textItemsMap.end(); ++it) {
            bool hidden = m_textDataMap[it.key()]["hidden"].toBool(false);
            it.value()->setVisible(!hidden || m_devMode);
            it.value()->setFlag(QGraphicsItem::ItemIsMovable, m_devMode);
            it.value()->setFlag(QGraphicsItem::ItemIsSelectable, m_devMode);
            it.value()->setTextInteractionFlags(m_devMode ? Qt::NoTextInteraction : Qt::TextBrowserInteraction);
        }

        if (m_devMode) {
            if (m_player) m_player->stopWalking();
            m_hasPendingAction = false;
            statusBar()->showMessage("Editor attivo: trascina oggetti/testi/walkbox, doppio clic per vertici walkbox, T per testo");
        } else {
            statusBar()->clearMessage();
        }

        QTimer::singleShot(0, this, [this]() {
            if (m_scene) ui->graphicsView->fitInView(m_scene->sceneRect(), Qt::IgnoreAspectRatio);
        });
        return;
    }

    if (m_devMode && event->key() == Qt::Key_T) {
        addTextBoxDialog();
        return;
    }
#endif

    if (event->key() == Qt::Key_F11) {
        if (isFullScreen()) showNormal();
        else showFullScreen();
        event->accept();
        return;
    }

    if ((event->key() == Qt::Key_E || event->key() == Qt::Key_Space) && !m_hoveredHotspotId.isEmpty()) {
        openHotspotContextMenu(m_hoveredHotspotObj, m_hoveredHotspotItem, m_hoveredHotspotSprite, QCursor::pos());
        return;
    }
    QMainWindow::keyPressEvent(event);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (!m_devMode && isActiveWindow() && (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease)) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->isAutoRepeat()) return true;

        int k = keyEvent->key();
        bool isMoveKey = (k == m_keyUp || k == m_keyDown || k == m_keyLeft || k == m_keyRight ||
                          k == Qt::Key_W || k == Qt::Key_S || k == Qt::Key_A || k == Qt::Key_D);

        if (isMoveKey) {
            if (event->type() == QEvent::KeyPress) m_pressedKeys.insert(k);
            else m_pressedKeys.remove(k);
            updatePlayerKeyboardMovement();
            return true;
        }

        if (event->type() == QEvent::KeyPress && (k == m_keyInteract || k == Qt::Key_Space)) {
            if (!m_hoveredHotspotId.isEmpty()) {
                openHotspotContextMenu(m_hoveredHotspotObj, m_hoveredHotspotItem, m_hoveredHotspotSprite, QCursor::pos());
                return true;
            }
            if (HotspotItem *nearItem = findNearestHotspot(170.0)) {
                QString nearId = m_hotspotItemsMap.key(nearItem);
                QJsonObject nearObj = m_hotspotDataMap.value(nearId);
                QPoint screenPos = ui->graphicsView->mapToGlobal(
                    ui->graphicsView->mapFromScene(nearItem->sceneBoundingRect().center())
                    );
                openHotspotContextMenu(nearObj, nearItem, nearItem->pixmap(), screenPos);
                return true;
            }
        }
    }

    if (watched == ui->graphicsView->viewport()) {
        if (m_devMode && event->type() == QEvent::MouseMove) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            QPointF scenePos = ui->graphicsView->mapToScene(mouseEvent->pos());
            int x = qBound(0, static_cast<int>(scenePos.x()), 1920);
            int y = qBound(0, static_cast<int>(scenePos.y()), 1080);
            statusBar()->showMessage(QString("Cursore Scena -> x = %1, y = %2").arg(x).arg(y));
        }
#ifdef MISTERY_EDITOR
        else if (m_devMode && event->type() == QEvent::MouseButtonDblClick) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton && m_walkboxEditor && m_walkboxEditor->hasWalkboxes()) {
                QPointF scenePos = ui->graphicsView->mapToScene(mouseEvent->pos());
                m_walkboxEditor->insertVertexAt(scenePos);
                statusBar()->showMessage("Nuovo vertice aggiunto alla Walkbox!", 2500);
                return true;
            }
        }
        else if (m_devMode && event->type() == QEvent::MouseButtonPress) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                QPointF scenePos = ui->graphicsView->mapToScene(mouseEvent->pos());
                QGraphicsItem *clickedItem = m_scene->itemAt(scenePos, ui->graphicsView->transform());
                if (!dynamic_cast<HotspotItem *>(clickedItem)) {
                    m_selectedEditId.clear();
                    if (m_editorSidebar) m_editorSidebar->clearSelection();
                    for (auto it = m_devOutlinesMap.begin(); it != m_devOutlinesMap.end(); ++it) {
                        it.value()->setPen(QPen(QColor("#e5c07b"), 3, Qt::DashLine));
                    }
                }
            }
        }
#endif
        else if (!m_devMode && event->type() == QEvent::MouseButtonPress) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton && m_player) {
                QPointF scenePos = ui->graphicsView->mapToScene(mouseEvent->pos());
                QGraphicsItem *clickedItem = m_scene->itemAt(scenePos, ui->graphicsView->transform());
                if (!dynamic_cast<HotspotItem *>(clickedItem)) {
                    m_hasPendingAction = false;
                    QList<QPointF> path = WalkboxHelper::findPath(m_currentWalkboxes, m_player->pos(), scenePos, m_walkboxSmooth);
                    m_player->walkPath(path);
                }
            }

        }
    }

    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::setupTheme()
{
    ui->graphicsView->setFocusPolicy(Qt::NoFocus);
    ui->inventoryList->setFocusPolicy(Qt::NoFocus);
    ui->graphicsView->setFrameShape(QFrame::NoFrame);
    ui->graphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->graphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->graphicsView->setRenderHint(QPainter::Antialiasing);

    ui->dialogueLabel->setWordWrap(true);
    ui->dialogueLabel->setTextFormat(Qt::RichText);
    ui->dialogueLabel->setMinimumHeight(70);

    ui->inventoryList->setIconSize(QSize(40, 40));
    ui->inventoryList->setSpacing(6);
    ui->inventoryList->setMovement(QListView::Static);

    auto applyAdaptiveStyle = [this]() {
        bool isDark = (QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark)
        || (qApp->palette().color(QPalette::Window).lightness() < 128);

#ifdef Q_OS_LINUX
        if (!isDark) {
            QSettings kdeCfg(QDir::homePath() + "/.config/kdeglobals", QSettings::IniFormat);
            QString winBg = kdeCfg.value("Colors:Window/BackgroundNormal").toString();
            if (!winBg.isEmpty()) {
                QStringList rgb = winBg.split(',');
                if (rgb.size() >= 3) {
                    QColor c(rgb[0].toInt(), rgb[1].toInt(), rgb[2].toInt());
                    if (c.isValid() && c.lightness() < 128) isDark = true;
                }
            }
            if (!isDark && kdeCfg.value("General/ColorScheme").toString().toLower().contains("dark")) {
                isDark = true;
            }
        }
        if (!isDark) {
            QProcess proc;
            proc.start("gsettings", {"get", "org.gnome.desktop.interface", "color-scheme"});
            if (proc.waitForFinished(300)) {
                QString out = QString::fromUtf8(proc.readAllStandardOutput()).toLower();
                if (out.contains("dark")) isDark = true;
            }
        }
#endif

        if (isDark) {
            qApp->setStyle("Fusion");
            QPalette darkPal;
            darkPal.setColor(QPalette::Window, QColor("#1e2127"));
            darkPal.setColor(QPalette::WindowText, QColor("#e6e6e6"));
            darkPal.setColor(QPalette::Base, QColor("#16181d"));
            darkPal.setColor(QPalette::AlternateBase, QColor("#252932"));
            darkPal.setColor(QPalette::ToolTipBase, QColor("#1e2127"));
            darkPal.setColor(QPalette::ToolTipText, QColor("#e6e6e6"));
            darkPal.setColor(QPalette::Text, QColor("#e6e6e6"));
            darkPal.setColor(QPalette::Button, QColor("#262b36"));
            darkPal.setColor(QPalette::ButtonText, QColor("#e6e6e6"));
            darkPal.setColor(QPalette::BrightText, Qt::white);
            darkPal.setColor(QPalette::Link, QColor("#61afef"));
            darkPal.setColor(QPalette::Highlight, QColor("#363d4a"));
            darkPal.setColor(QPalette::HighlightedText, QColor("#ffffff"));
            darkPal.setColor(QPalette::Mid, QColor("#3e4451"));
            qApp->setPalette(darkPal);
        }

        QString accentColor = isDark ? "#e5c07b" : "#b57614";
        QString viewBg      = isDark ? "#0d0e11" : "#1e2127";

        this->setStyleSheet(QString(R"(
            QGraphicsView {
                background-color: %1;
                border: 2px solid palette(mid);
                border-radius: 8px;
            }
            QLabel#dialogueLabel {
                background-color: palette(base);
                color: palette(text);
                border: 1px solid palette(mid);
                border-left: 4px solid %2;
                border-radius: 6px;
                padding: 12px 16px;
                font-size: 15px;
                line-height: 1.4;
            }
            QPushButton {
                border-radius: 6px;
                padding: 7px 14px;
                font-size: 14px;
                text-align: left;
            }
            QListWidget {
                background-color: palette(base);
                border: 1px solid palette(mid);
                border-radius: 6px;
                padding: 4px;
            }
            QListWidget::item {
                background-color: palette(alternate-base);
                border: 1px solid palette(mid);
                border-radius: 6px;
                padding: 6px;
                margin-bottom: 2px;
            }
            QListWidget::item:selected {
                background-color: palette(highlight);
                color: palette(highlighted-text);
                border: 2px solid %2;
            }
        )").arg(viewBg, accentColor));
    };

    applyAdaptiveStyle();
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, applyAdaptiveStyle);
}



#ifdef MISTERY_EDITOR
void MainWindow::setupEditorDock()
{
    m_editorSidebar = new EditorSidebar(this);
    addDockWidget(Qt::RightDockWidgetArea, m_editorSidebar);
    m_editorSidebar->hide();

    connect(m_editorSidebar, &EditorSidebar::roomSelected, this, [this](const QString &roomId) {
        if (roomId != m_state.currentRoom()) loadRoom(roomId);
    });
    connect(m_editorSidebar, &EditorSidebar::newRoomRequested, this, [this]() { openRoomSettingsDialog(true); });
    connect(m_editorSidebar, &EditorSidebar::roomSettingsRequested, this, [this]() { openRoomSettingsDialog(false); });
    connect(m_editorSidebar, &EditorSidebar::openWorldMapRequested, this, [this]() {
        WorldMapDialog dlg(m_loader, m_state.currentRoom(), this);
        if (dlg.exec() == QDialog::Accepted && !dlg.selectedRoomToOpen().isEmpty()) {
            loadRoom(dlg.selectedRoomToOpen());
        } else {
            loadRoom(m_state.currentRoom());
        }
    });

    connect(m_editorSidebar, &EditorSidebar::addHotspotRequested, this, &MainWindow::addHotspotDialog);
    connect(m_editorSidebar, &EditorSidebar::addInvisibleZoneRequested, this, &MainWindow::addInvisibleZoneQuick);
    connect(m_editorSidebar, &EditorSidebar::duplicateSelectedRequested, this, &MainWindow::duplicateSelectedHotspot);
    connect(m_editorSidebar, &EditorSidebar::addTextBoxRequested, this, &MainWindow::addTextBoxDialog);
    connect(m_editorSidebar, &EditorSidebar::openItemsCatalogRequested, this, &MainWindow::openItemsCatalogDialog);
    connect(m_editorSidebar, &EditorSidebar::openCharactersEditorRequested, this, &MainWindow::openCharactersEditorDialog);
    connect(m_editorSidebar, &EditorSidebar::walkboxEditRequested, this, [this]() {
        if (!m_walkboxEditor) return;
        m_walkboxEditor->addWalkboxPolygon();
        statusBar()->showMessage("Poligono Walkbox aggiunto! Sovrapponi più poligoni o regola 'Curva' (0-3).", 4000);
    });
    connect(m_editorSidebar, &EditorSidebar::walkboxSmoothChanged, this, [this](int smooth) {
        if (m_walkboxEditor) m_walkboxEditor->setSmoothIterations(smooth);
    });

    connect(m_editorSidebar, &EditorSidebar::zOrderChanged, this, [this](int delta) {
        if (m_selectedEditId.isEmpty() || !m_hotspotItemsMap.contains(m_selectedEditId)) return;
        int currentZ = m_hotspotDataMap[m_selectedEditId]["z"].toInt(1);
        int newZ = qMax(1, currentZ + delta);
        m_hotspotDataMap[m_selectedEditId]["z"] = newZ;
        m_hotspotItemsMap[m_selectedEditId]->setZValue(newZ);
        updateEditorSelection(m_selectedEditId);
    });

    connect(m_editorSidebar, &EditorSidebar::removeSelectedRequested, this, [this]() {
        if (m_selectedEditId.isEmpty()) return;
        QString idToRemove = m_selectedEditId;
        if (m_hotspotItemsMap.contains(idToRemove)) {
            m_scene->removeItem(m_hotspotItemsMap[idToRemove]);
            delete m_hotspotItemsMap[idToRemove];
            m_hotspotItemsMap.remove(idToRemove);
        }
        if (m_devOutlinesMap.contains(idToRemove)) {
            m_scene->removeItem(m_devOutlinesMap[idToRemove]);
            delete m_devOutlinesMap[idToRemove];
            m_devOutlinesMap.remove(idToRemove);
        }
        m_hotspotDataMap.remove(idToRemove);
        m_hotspotOrder.removeAll(idToRemove);
        m_editorSidebar->removeHotspotEntry(idToRemove);
        m_selectedEditId.clear();
        m_editorSidebar->clearSelection();
        m_editorSidebar->setInfoText("Oggetto rimosso. Ricorda di salvare.");
    });

    connect(m_editorSidebar, &EditorSidebar::saveRoomRequested, this, [this]() {
        QJsonArray updatedHotspots;
        for (const QString &id : m_hotspotOrder) {
            if (m_hotspotDataMap.contains(id)) updatedHotspots.append(m_hotspotDataMap[id]);
        }
        QJsonArray updatedTexts;
        for (const QString &id : m_textOrder) {
            if (m_textDataMap.contains(id)) {
                if (m_textItemsMap.contains(id)) {
                    QPointF pos = m_textItemsMap[id]->pos();
                    m_textDataMap[id]["x"] = qBound(0, static_cast<int>(pos.x()), 1920);
                    m_textDataMap[id]["y"] = qBound(0, static_cast<int>(pos.y()), 1080);
                }
                updatedTexts.append(m_textDataMap[id]);
            }
        }
        QList<QPolygonF> wbToSave = m_walkboxEditor ? m_walkboxEditor->walkboxes() : QList<QPolygonF>();
        int smoothToSave = m_walkboxEditor ? m_walkboxEditor->smoothIterations() : 0;
        QPointF psToSave = m_walkboxEditor ? m_walkboxEditor->playerStart() : QPointF(-1, -1);

        if (m_loader.saveRoomToDisk(m_state.currentRoom(), updatedHotspots, updatedTexts, wbToSave, smoothToSave, psToSave)) {
            statusBar()->showMessage("Stanza, walkbox e testi salvati su disco! Ricarico...", 3000);
            loadRoom(m_state.currentRoom());
        } else {
            statusBar()->showMessage("Errore durante il salvataggio del file .toml su disco.", 4000);
        }
    });


    connect(m_editorSidebar, &EditorSidebar::hotspotSelected, this, &MainWindow::updateEditorSelection);
    connect(m_editorSidebar, &EditorSidebar::hotspotEditRequested, this, &MainWindow::editHotspotPropertiesDialog);
}
void MainWindow::addHotspotDialog()
{
    QDialog dlg(this);
    dlg.setWindowTitle("Crea Nuovo Hotspot");
    dlg.setStyleSheet(this->styleSheet());

    QFormLayout form(&dlg);
    QLineEdit *idEdit = new QLineEdit(&dlg);
    idEdit->setPlaceholderText("es. chiave_segreta");
    QLineEdit *nameEdit = new QLineEdit(&dlg);
    nameEdit->setPlaceholderText("es. Chiave Segreta");
    QLineEdit *descEdit = new QLineEdit(&dlg);
    descEdit->setPlaceholderText("es. Una vecchia chiave arrugginita.");
    QComboBox *typeCombo = new QComboBox(&dlg);
    typeCombo->addItems({"Oggetto raccoglibile", "Punto interattivo / Porta", "Personaggio"});
    QSpinBox *wSpin = new QSpinBox(&dlg);
    wSpin->setRange(10, 1920);
    wSpin->setValue(100);
    QSpinBox *hSpin = new QSpinBox(&dlg);
    hSpin->setRange(10, 1080);
    hSpin->setValue(100);
    QCheckBox *invisibleCheck = new QCheckBox("Zona invisibile (sopra elemento dello sfondo)", &dlg);

    QHBoxLayout *spriteRow = new QHBoxLayout();
    QLineEdit *spriteEdit = new QLineEdit(&dlg);
    spriteEdit->setPlaceholderText("opzionale: assets/nome.png");
    QPushButton *browseBtn = new QPushButton("Sfoglia...", &dlg);
    spriteRow->addWidget(spriteEdit);
    spriteRow->addWidget(browseBtn);

    connect(browseBtn, &QPushButton::clicked, this, [this, spriteEdit]() {
        QString file = QFileDialog::getOpenFileName(this, "Scegli Immagine PNG", QDir::homePath(), "Immagini (*.png *.jpg *.webp)");
        if (!file.isEmpty()) {
            QFileInfo fi(file);
            QString destDir = m_loader.sourceStoryPath() + "/assets";
            QDir().mkpath(destDir);
            QString destPath = destDir + "/" + fi.fileName();
            if (file != destPath) {
                QFile::remove(destPath);
                QFile::copy(file, destPath);
            }
            spriteEdit->setText("assets/" + fi.fileName());
        }
    });

    form.addRow("ID univoco:", idEdit);
    form.addRow("Nome:", nameEdit);
    form.addRow("Descrizione:", descEdit);
    form.addRow("Tipo:", typeCombo);
    form.addRow("Larghezza:", wSpin);
    form.addRow("Altezza:", hSpin);
    form.addRow("Immagine:", spriteRow);
    form.addRow("", invisibleCheck);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted && !idEdit->text().trimmed().isEmpty()) {
        QString id = idEdit->text().trimmed();
        if (m_hotspotDataMap.contains(id)) {
            statusBar()->showMessage("Errore: esiste gia un oggetto con ID " + id, 3000);
            return;
        }
        QString name = nameEdit->text().trimmed().isEmpty() ? id : nameEdit->text().trimmed();
        QString desc = descEdit->text().trimmed();
        int typeIdx = typeCombo->currentIndex();
        int w = wSpin->value();
        int h = hSpin->value();
        QString spritePath = spriteEdit->text().trimmed();

        QJsonObject newObj;
        newObj["id"] = id;
        newObj["name"] = name;
        newObj["x"] = 900;
        newObj["y"] = 500;
        newObj["width"] = w;
        newObj["height"] = h;

        if (invisibleCheck->isChecked()) {
            newObj["invisible"] = true;
            newObj["color"] = "transparent";
        } else if (!spritePath.isEmpty()) {
            newObj["sprite"] = spritePath;
        } else {
            newObj["color"] = "#98c379";
        }
        if (!desc.isEmpty()) newObj["examine"] = desc;

        if (typeIdx == 0) {
            newObj["collectible"] = true;
            newObj["dialogue"] = desc.isEmpty() ? ("Hai raccolto " + name + "!") : desc;
        } else if (typeIdx == 1) {
            newObj["collectible"] = false;
            newObj["dialogueUnlocked"] = desc.isEmpty() ? "Osservi con attenzione." : desc;
        } else {
            newObj["type"] = "character";
            newObj["characterId"] = id;
        }

        HotspotItem *item = new HotspotItem(id, QPixmap());
        QPixmap sprite = applyHotspotVisuals(item, newObj);
        item->setPos(900, 500);
        item->setEditMode(true);
        m_scene->addItem(item);

        registerHotspotInEditor(newObj, item);
        connectHotspotSignals(item, newObj, sprite);
        updateEditorSelection(id);
        statusBar()->showMessage("Oggetto creato! Trascinalo e poi premi 'Salva Stanza su Disco'.", 4000);
    }
}

void MainWindow::addInvisibleZoneQuick()
{
    int idx = 1;
    QString id;
    do {
        id = QString("zona_%1").arg(idx++);
    } while (m_hotspotDataMap.contains(id));

    QJsonObject newObj;
    newObj["id"] = id;
    newObj["name"] = "Zona Interattiva " + QString::number(idx - 1);
    newObj["x"] = 890;
    newObj["y"] = 470;
    newObj["width"] = 140;
    newObj["height"] = 140;
    newObj["invisible"] = true;
    newObj["collectible"] = false;
    newObj["examine"] = "Osservi con attenzione questo punto.";
    newObj["dialogueUnlocked"] = "Non sembra esserci altro qui.";

    HotspotItem *item = new HotspotItem(id, QPixmap());
    QPixmap sprite = applyHotspotVisuals(item, newObj);
    item->setPos(890, 470);
    item->setEditMode(true);
    m_scene->addItem(item);

    registerHotspotInEditor(newObj, item);
    connectHotspotSignals(item, newObj, sprite);
    updateEditorSelection(id);
    statusBar()->showMessage("Zona invisibile [" + id + "] creata! Trascinala sopra lo sfondo.", 4000);
}

void MainWindow::duplicateSelectedHotspot()
{
    if (m_selectedEditId.isEmpty() || !m_hotspotDataMap.contains(m_selectedEditId)) return;

    QJsonObject copyObj = m_hotspotDataMap[m_selectedEditId];
    QString baseId = copyObj["id"].toString();
    int idx = 1;
    QString newId;
    do {
        newId = QString("%1_copia_%2").arg(baseId).arg(idx++);
    } while (m_hotspotDataMap.contains(newId));

    int newX = qBound(0, copyObj["x"].toInt(900) + 25, 1920);
    int newY = qBound(0, copyObj["y"].toInt(500) + 25, 1080);

    copyObj["id"] = newId;
    copyObj["name"] = copyObj["name"].toString(baseId) + " (copia)";
    copyObj["x"] = newX;
    copyObj["y"] = newY;

    HotspotItem *item = new HotspotItem(newId, QPixmap());
    QPixmap sprite = applyHotspotVisuals(item, copyObj);
    item->setPos(newX, newY);
    item->setZValue(copyObj["z"].toInt(1));
    item->setEditMode(true);
    m_scene->addItem(item);

    registerHotspotInEditor(copyObj, item);
    connectHotspotSignals(item, copyObj, sprite);
    updateEditorSelection(newId);
    statusBar()->showMessage("Duplicato in [" + newId + "]. Ricorda di salvare!", 4000);
}

void MainWindow::addTextBoxDialog()
{
    QDialog dlg(this);
    dlg.setWindowTitle("Aggiungi Riquadro Testo / Documento");
    dlg.setStyleSheet(this->styleSheet());
    dlg.setMinimumWidth(420);

    QFormLayout form(&dlg);
    QLineEdit *idEdit = new QLineEdit(&dlg);
    idEdit->setPlaceholderText("es. diario_pag1");

    QTextEdit *textEdit = new QTextEdit(&dlg);
    textEdit->setPlaceholderText("Testo HTML (es. <b>Titolo</b><br><a href='text:pag2'>Pagina 2</a>)");
    textEdit->setMaximumHeight(120);

    QFontComboBox *fontCombo = new QFontComboBox(&dlg);
    QSpinBox *sizeSpin = new QSpinBox(&dlg);
    sizeSpin->setRange(10, 72);
    sizeSpin->setValue(18);

    QSpinBox *wSpin = new QSpinBox(&dlg);
    wSpin->setRange(100, 1920);
    wSpin->setValue(450);

    QLineEdit *colorEdit = new QLineEdit("#f0f0f0", &dlg);
    QCheckBox *hiddenCheck = new QCheckBox("Nascosto all'inizio (apribile solo tramite link)", &dlg);

    form.addRow("ID testo:", idEdit);
    form.addRow("Contenuto:", textEdit);
    form.addRow("Carattere (Font):", fontCombo);
    form.addRow("Dimensione:", sizeSpin);
    form.addRow("Larghezza testo:", wSpin);
    form.addRow("Colore testo:", colorEdit);
    form.addRow("", hiddenCheck);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted && !textEdit->toPlainText().trimmed().isEmpty()) {
        QString id = idEdit->text().trimmed().isEmpty()
        ? QString("testo_%1").arg(m_textOrder.size() + 1)
        : idEdit->text().trimmed();

        QJsonObject textObj;
        textObj["id"] = id;
        textObj["text"] = textEdit->toPlainText().trimmed();
        textObj["x"] = 700;
        textObj["y"] = 200;
        textObj["width"] = wSpin->value();
        textObj["fontFamily"] = fontCombo->currentFont().family();
        textObj["fontSize"] = sizeSpin->value();
        textObj["color"] = colorEdit->text().trimmed();
        if (hiddenCheck->isChecked()) textObj["hidden"] = true;

        createSceneTextItem(textObj);
        statusBar()->showMessage("Testo aggiunto! Trascinalo direttamente con il mouse e salva la stanza.", 4000);
    }
}
#endif
void MainWindow::createSceneTextItem(const QJsonObject &obj)
{
    QString id = obj["id"].toString();
    QString text = obj["text"].toString();
    QString fontFamily = obj["fontFamily"].toString("Noto Sans");
    int fontSize = obj["fontSize"].toInt(18);
    QString color = obj["color"].toString("#f0f0f0");
    int w = obj["width"].toInt(450);
    bool hidden = obj["hidden"].toBool(false);

    QGraphicsTextItem *textItem = m_scene->addText("");
    textItem->setHtml(text);
    textItem->setFont(QFont(fontFamily, fontSize));
    textItem->setDefaultTextColor(QColor(color));
    textItem->setTextWidth(w);
    textItem->setPos(obj["x"].toInt(100), obj["y"].toInt(100));
    textItem->setZValue(60000);
    textItem->setVisible(!hidden || m_devMode);

    textItem->setTextInteractionFlags(m_devMode ? Qt::NoTextInteraction : Qt::TextBrowserInteraction);
    textItem->setFlag(QGraphicsItem::ItemIsMovable, m_devMode);
    textItem->setFlag(QGraphicsItem::ItemIsSelectable, m_devMode);

    connect(textItem, &QGraphicsTextItem::linkActivated, this, &MainWindow::handleTextLink);

    if (!m_textOrder.contains(id)) m_textOrder.append(id);
    m_textDataMap[id] = obj;
    m_textItemsMap[id] = textItem;
}

void MainWindow::handleTextLink(const QString &target)
{
    if (m_devMode) return;

    if (target.startsWith("text:")) {
        QString nextTextId = target.mid(5);
        for (auto it = m_textItemsMap.begin(); it != m_textItemsMap.end(); ++it) {
            it.value()->setVisible(it.key() == nextTextId);
        }
    } else if (target.startsWith("room:")) {
        loadRoom(target.mid(5));
    }
}

#ifdef MISTERY_EDITOR
void MainWindow::registerHotspotInEditor(const QJsonObject &obj, HotspotItem *item)
{
    QString id = obj["id"].toString();
    QString name = obj["name"].toString(id);

    QPen devPen(QColor("#e5c07b"), 3, Qt::DashLine);
    QGraphicsRectItem *outline = m_scene->addRect(item->boundingRect(), devPen);
    outline->setPos(item->pos());
    outline->setZValue(100);
    outline->setVisible(m_devMode);

    if (!m_hotspotOrder.contains(id)) m_hotspotOrder.append(id);
    m_hotspotDataMap[id] = obj;
    m_hotspotItemsMap[id] = item;
    m_devOutlinesMap[id] = outline;

    if (m_editorSidebar) m_editorSidebar->addHotspotEntry(id, name);

    connect(item, &HotspotItem::positionChanged, this, [this](const QString &movedId, QPointF newPos) {
        int x = qBound(0, static_cast<int>(newPos.x()), 1920);
        int y = qBound(0, static_cast<int>(newPos.y()), 1080);
        if (m_devOutlinesMap.contains(movedId)) m_devOutlinesMap[movedId]->setPos(x, y);
        if (m_hotspotDataMap.contains(movedId)) {
            m_hotspotDataMap[movedId]["x"] = x;
            m_hotspotDataMap[movedId]["y"] = y;
        }
        updateEditorSelection(movedId);
    });
    connect(item, &HotspotItem::selectedInEdit, this, &MainWindow::updateEditorSelection);
}

void MainWindow::updateEditorSelection(const QString &hotspotId)
{
    m_selectedEditId = hotspotId;
    if (!m_hotspotItemsMap.contains(hotspotId)) return;

    QPointF pos = m_hotspotItemsMap[hotspotId]->pos();
    int zVal = m_hotspotDataMap[hotspotId]["z"].toInt(1);
    if (m_editorSidebar) {
        m_editorSidebar->selectHotspot(hotspotId, static_cast<int>(pos.x()), static_cast<int>(pos.y()), zVal);
    }

    for (auto it = m_devOutlinesMap.begin(); it != m_devOutlinesMap.end(); ++it) {
        QColor c = (it.key() == hotspotId) ? QColor("#e06c75") : QColor("#e5c07b");
        it.value()->setPen(QPen(c, 3, Qt::DashLine));
    }
}

void MainWindow::editHotspotPropertiesDialog(const QString &hotspotId)
{
    if (!m_hotspotDataMap.contains(hotspotId)) return;

    HotspotPropertiesDialog dlg(hotspotId, m_hotspotDataMap[hotspotId], m_itemsData, m_hotspotOrder, m_loader, this);
    if (dlg.exec() == QDialog::Accepted) {
        QJsonObject obj = dlg.updatedData();
        m_hotspotDataMap[hotspotId] = obj;

        if (m_hotspotItemsMap.contains(hotspotId)) {
            applyHotspotVisuals(m_hotspotItemsMap[hotspotId], obj);
            if (m_devOutlinesMap.contains(hotspotId)) {
                m_devOutlinesMap[hotspotId]->setRect(m_hotspotItemsMap[hotspotId]->boundingRect());
            }
        }
        if (m_editorSidebar) m_editorSidebar->updateHotspotEntryLabel(hotspotId, obj["name"].toString());
        statusBar()->showMessage("Proprieta aggiornate per [" + hotspotId + "]. Ricorda di salvare su disco!", 4000);
    }
}

void MainWindow::openItemsCatalogDialog()
{
    ItemsCatalogDialog dlg(m_itemsData, m_loader, this);
    if (dlg.exec() == QDialog::Accepted) {
        m_itemsData = dlg.itemsData();
        rebuildInventoryUi();
        statusBar()->showMessage("Catalogo items.toml salvato su disco!", 3500);
    }
}

void MainWindow::openCharactersEditorDialog()
{
    CharactersEditorDialog dlg(m_charactersData, m_loader, this);
    if (dlg.exec() == QDialog::Accepted) {
        m_charactersData = dlg.charactersData();
        QString activeCharId = dlg.activeCharacterId();

        if (dlg.shouldPlaceInRoom() && !activeCharId.isEmpty() && !m_hotspotDataMap.contains(activeCharId)) {
            QJsonObject cObj = m_charactersData[activeCharId].toObject();
            QString cName = cObj["name"].toString(activeCharId);
            QString cColor = cObj["color"].toString("#61afef");

            QJsonObject charHotspot;
            charHotspot["id"] = activeCharId;
            charHotspot["name"] = cName;
            charHotspot["type"] = "character";
            charHotspot["characterId"] = activeCharId;
            charHotspot["x"] = 900;
            charHotspot["y"] = 500;
            charHotspot["width"] = 120;
            charHotspot["height"] = 240;
            charHotspot["color"] = cColor;
            charHotspot["examine"] = "Parla con " + cName + ".";

            m_hotspotOrder.append(activeCharId);
            m_hotspotDataMap[activeCharId] = charHotspot;

            QJsonArray updatedHotspots;
            for (const QString &id : m_hotspotOrder) {
                if (m_hotspotDataMap.contains(id)) updatedHotspots.append(m_hotspotDataMap[id]);
            }
            QJsonArray updatedTexts;
            for (const QString &id : m_textOrder) {
                if (m_textDataMap.contains(id)) updatedTexts.append(m_textDataMap[id]);
            }

            m_loader.saveRoomToDisk(m_state.currentRoom(), updatedHotspots, updatedTexts);
            loadRoom(m_state.currentRoom());
        }
        statusBar()->showMessage("Personaggi salvati su disco!", 3500);
    }
}
void MainWindow::refreshEditorRoomsCombo()
{
    if (!m_editorSidebar) return;

    QSet<QString> roomIds;
    QString baseRoomsPath = m_loader.sourceStoryPath() + "/rooms";
    QDir rootDir(baseRoomsPath);

    QDirIterator it(baseRoomsPath, QStringList() << "*.toml", QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QString fullPath = it.next();
        QString relPath = rootDir.relativeFilePath(fullPath);
        roomIds.insert(relPath.left(relPath.length() - 5));
    }

    QStringList sorted = roomIds.values();
    sorted.sort();
    m_editorSidebar->refreshRoomsList(sorted, m_state.currentRoom());
}

void MainWindow::openRoomSettingsDialog(bool createNew)
{
    QString currentId = m_state.currentRoom();
    QJsonObject curData = createNew ? QJsonObject() : m_loader.loadRoom(currentId);
    QJsonObject curPlayer = curData["player"].toObject();

    QDialog dlg(this);
    dlg.setWindowTitle(createNew ? "Crea Nuova Stanza" : ("Impostazioni Stanza e Protagonista: " + currentId));
    dlg.setStyleSheet(this->styleSheet());
    dlg.setMinimumWidth(480);

    QFormLayout form(&dlg);

    QLineEdit *idEdit = new QLineEdit(createNew ? "" : currentId, &dlg);
    idEdit->setPlaceholderText("es. taverna oppure paese1/taverna");
    idEdit->setEnabled(createNew);

    QLineEdit *titleEdit = new QLineEdit(curData["title"].toString(), &dlg);
    titleEdit->setPlaceholderText("es. La Taverna del Porto");

    QHBoxLayout *bgRow = new QHBoxLayout();
    QLineEdit *bgEdit = new QLineEdit(curData["background"].toString(), &dlg);
    bgEdit->setPlaceholderText("opzionale: assets/sfondo.png");
    QPushButton *browseBgBtn = new QPushButton("Sfoglia...", &dlg);
    bgRow->addWidget(bgEdit);
    bgRow->addWidget(browseBgBtn);

    QHBoxLayout *colorRow = new QHBoxLayout();
    QLineEdit *colorEdit = new QLineEdit(curData["backgroundColor"].toString("#21252b"), &dlg);
    QPushButton *pickColorBtn = new QPushButton("Colore...", &dlg);
    colorRow->addWidget(colorEdit);
    colorRow->addWidget(pickColorBtn);

    connect(browseBgBtn, &QPushButton::clicked, &dlg, [&]() {
        QString file = QFileDialog::getOpenFileName(&dlg, "Scegli Immagine di Sfondo", QDir::homePath(), "Immagini (*.png *.jpg *.jpeg *.webp)");
        if (!file.isEmpty()) {
            QFileInfo fi(file);
            QString destDir = m_loader.sourceStoryPath() + "/assets";
            QDir().mkpath(destDir);
            QString destPath = destDir + "/" + fi.fileName();
            if (file != destPath) {
                QFile::remove(destPath);
                QFile::copy(file, destPath);
            }
            bgEdit->setText("assets/" + fi.fileName());
        }
    });

    connect(pickColorBtn, &QPushButton::clicked, &dlg, [&]() {
        QColor c = QColorDialog::getColor(QColor(colorEdit->text()), &dlg, "Colore Sfondo Stanza");
        if (c.isValid()) colorEdit->setText(c.name());
    });

    form.addRow("ID Stanza:", idEdit);
    form.addRow("Titolo:", titleEdit);
    form.addRow("Immagine Sfondo:", bgRow);
    form.addRow("Colore di base:", colorRow);

    // Sezione Protagonista [player]
    QCheckBox *enablePlayerCheck = new QCheckBox("Abilita Protagonista camminabile in questa stanza", &dlg);
    bool hasPlayer = curData.contains("player") || curData.contains("walkbox") || curData.contains("playerStart");
    enablePlayerCheck->setChecked(hasPlayer);

    QHBoxLayout *pSpriteRow = new QHBoxLayout();
    QLineEdit *pSpriteEdit = new QLineEdit(curPlayer["spriteSheet"].toString("assets/sprites/detective_walk.png"), &dlg);
    QPushButton *browsePlayerBtn = new QPushButton("Sfoglia...", &dlg);
    pSpriteRow->addWidget(pSpriteEdit);
    pSpriteRow->addWidget(browsePlayerBtn);

    connect(browsePlayerBtn, &QPushButton::clicked, &dlg, [&]() {
        QString file = QFileDialog::getOpenFileName(&dlg, "Scegli Sprite Sheet Protagonista", QDir::homePath(), "Immagini (*.png *.webp)");
        if (!file.isEmpty()) {
            QFileInfo fi(file);
            QString destDir = m_loader.sourceStoryPath() + "/assets/sprites";
            QDir().mkpath(destDir);
            QString destPath = destDir + "/" + fi.fileName();
            if (file != destPath) {
                QFile::remove(destPath);
                QFile::copy(file, destPath);
            }
            pSpriteEdit->setText("assets/sprites/" + fi.fileName());
            enablePlayerCheck->setChecked(true);
        }
    });

    QSpinBox *pFramesSpin = new QSpinBox(&dlg);
    pFramesSpin->setRange(1, 64);
    pFramesSpin->setValue(curPlayer["frameCount"].toInt(1));

    QSpinBox *pMsSpin = new QSpinBox(&dlg);
    pMsSpin->setRange(30, 2000);
    pMsSpin->setSingleStep(10);
    pMsSpin->setValue(curPlayer["frameMs"].toInt(110));

    QSpinBox *pSpeedSpin = new QSpinBox(&dlg);
    pSpeedSpin->setRange(50, 1500);
    pSpeedSpin->setSingleStep(20);
    pSpeedSpin->setValue(curPlayer["moveSpeed"].toInt(320));

    auto togglePlayerFields = [&](bool enabled) {
        pSpriteEdit->setEnabled(enabled);
        browsePlayerBtn->setEnabled(enabled);
        pFramesSpin->setEnabled(enabled);
        pMsSpin->setEnabled(enabled);
        pSpeedSpin->setEnabled(enabled);
    };
    togglePlayerFields(hasPlayer);
    connect(enablePlayerCheck, &QCheckBox::toggled, &dlg, togglePlayerFields);

    form.addRow("", enablePlayerCheck);
    form.addRow("Sprite Sheet PG:", pSpriteRow);
    form.addRow("Frame camminata:", pFramesSpin);
    form.addRow("Velocita frame (ms):", pMsSpin);
    form.addRow("Velocita passo (px/s):", pSpeedSpin);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        QString targetId = idEdit->text().trimmed().replace(" ", "_");
        if (targetId.isEmpty()) return;

        if (createNew && QFile::exists(m_loader.sourceStoryPath() + "/rooms/" + targetId + ".toml")) {
            statusBar()->showMessage("Esiste gia una stanza con ID: " + targetId, 4000);
            return;
        }

        QJsonObject playerCfg;
        if (enablePlayerCheck->isChecked()) {
            playerCfg["spriteSheet"] = pSpriteEdit->text().trimmed();
            playerCfg["frameCount"] = pFramesSpin->value();
            playerCfg["frameMs"] = pMsSpin->value();
            playerCfg["moveSpeed"] = pSpeedSpin->value();
        }

        QString title = titleEdit->text().trimmed().isEmpty() ? targetId : titleEdit->text().trimmed();
        if (m_loader.createOrUpdateRoomMetadata(targetId, title, bgEdit->text(), colorEdit->text(), createNew, playerCfg)) {
            statusBar()->showMessage(createNew ? "Nuova stanza creata!" : "Impostazioni stanza e protagonista aggiornate!", 3500);
            loadRoom(targetId);
        } else {
            statusBar()->showMessage("Errore durante il salvataggio della stanza!", 4000);
        }
    }
}

#endif

void MainWindow::setupMenu()
{
    QMenu *gameMenu = menuBar()->addMenu("Partita");

#ifdef MISTERY_EDITOR
    QAction *newStoryAct = gameMenu->addAction("Nuova Storia...");
    connect(newStoryAct, &QAction::triggered, this, &MainWindow::createNewStory);

    QAction *changeStoryAct = gameMenu->addAction("Cambia Storia...");
    connect(changeStoryAct, &QAction::triggered, this, &MainWindow::selectStory);

    QAction *exportAct = gameMenu->addAction("Esporta Eseguibile Standalone...");
    connect(exportAct, &QAction::triggered, this, &MainWindow::exportStandaloneBuild);

    QAction *setStoriesDirAct = gameMenu->addAction("Imposta Cartella Storie...");
    connect(setStoriesDirAct, &QAction::triggered, this, [this]() {
        QString dir = QFileDialog::getExistingDirectory(
            this,
            "Seleziona la cartella contenente le storie",
            StoryLoader::storiesRootPath()
            );
        if (!dir.isEmpty()) {
            StoryLoader::setCustomStoriesRootPath(dir);
            statusBar()->showMessage("Cartella storie impostata: " + dir, 4000);
            selectStory();
        }
    });

    gameMenu->addSeparator();
#endif

    QAction *saveAct = gameMenu->addAction("Salva Partita");
    saveAct->setShortcut(QKeySequence("Ctrl+S"));
    connect(saveAct, &QAction::triggered, this, &MainWindow::saveGame);

    QAction *loadAct = gameMenu->addAction("Carica Partita");
    loadAct->setShortcut(QKeySequence("Ctrl+L"));
    connect(loadAct, &QAction::triggered, this, &MainWindow::loadGame);

    gameMenu->addSeparator();
    QAction *aboutAct = gameMenu->addAction("Informazioni...");
    connect(aboutAct, &QAction::triggered, this, [this]() {
#ifdef APP_VERSION_STR
        QString ver = QStringLiteral(APP_VERSION_STR);
#else
        QString ver = "1.1.002";
#endif
        QDialog dlg(this);
        dlg.setWindowTitle("Informazioni su MisteryEngine");
        dlg.setStyleSheet(this->styleSheet());
        dlg.setMinimumWidth(380);

        QVBoxLayout lay(&dlg);
        QLabel *lbl = new QLabel(
            QString("<h3>MisteryEngine</h3>"
                    "<p>Versione / Build: <b>v %1</b><br>"
                    "Motore per avventure 2.5D punta e clicca.<br>"
                    "Compilato con Qt %2 (C++17)</p>")
                .arg(ver, QString::fromLatin1(qVersion())),
            &dlg
            );
        lbl->setWordWrap(true);
        lay.addWidget(lbl);

        QDialogButtonBox btns(QDialogButtonBox::Ok, &dlg);
        connect(&btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        lay.addWidget(&btns);
        dlg.exec();
    });

}

#ifdef MISTERY_EDITOR
void MainWindow::createNewStory()
{
    QDialog dlg(this);
    dlg.setWindowTitle("Crea Nuova Avventura");
    dlg.setStyleSheet(this->styleSheet());
    dlg.setMinimumWidth(380);

    QFormLayout form(&dlg);
    QLineEdit *idEdit = new QLineEdit(&dlg);
    idEdit->setPlaceholderText("es. mistero_villa");
    QLineEdit *titleEdit = new QLineEdit(&dlg);
    titleEdit->setPlaceholderText("es. Il Mistero della Villa");
    QLineEdit *authorEdit = new QLineEdit(&dlg);
    authorEdit->setPlaceholderText("Il tuo nome");

    form.addRow("ID Cartella:", idEdit);
    form.addRow("Titolo Storia:", titleEdit);
    form.addRow("Autore:", authorEdit);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted) return;

    QString storyId = idEdit->text().trimmed().toLower().replace(" ", "_");
    if (storyId.isEmpty()) return;

    QString title = titleEdit->text().trimmed().isEmpty() ? storyId : titleEdit->text().trimmed();
    QString author = authorEdit->text().trimmed().isEmpty() ? "Anonimo" : authorEdit->text().trimmed();

    StoryLoader tempLoader(storyId);
    QString basePath = tempLoader.sourceStoryPath();

    if (QDir(basePath).exists()) {
        statusBar()->showMessage("Esiste gia una storia con ID: " + storyId, 4000);
        return;
    }

    QDir().mkpath(basePath + "/assets");
    QDir().mkpath(basePath + "/rooms");

    QFile manifestFile(basePath + "/manifest.toml");
    if (manifestFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&manifestFile);
        out << "id = \"" << storyId << "\"\n";
        out << "title = \"" << title.replace("\"", "\\\"") << "\"\n";
        out << "author = \"" << author.replace("\"", "\\\"") << "\"\n";
        out << "startRoom = \"inizio\"\n";
        manifestFile.close();
    }

    QFile itemsFile(basePath + "/items.toml");
    if (itemsFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&itemsFile);
        out << "# Catalogo oggetti di " << title << "\n";
        itemsFile.close();
    }

    QFile charsFile(basePath + "/characters.toml");
    if (charsFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&charsFile);
        out << "# Personaggi e dialoghi di " << title << "\n";
        charsFile.close();
    }

    QFile startRoomFile(basePath + "/rooms/inizio.toml");
    if (startRoomFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&startRoomFile);
        out << "id = \"inizio\"\n";
        out << "title = \"Scena Iniziale\"\n";
        out << "backgroundColor = \"#21252b\"\n\n";
        out << "[[texts]]\n";
        out << "id = \"benvenuto\"\n";
        out << "text = \"<b>" << title << "</b><br>Premi F12 per aprire l'editor e iniziare a costruire questa scena!\"\n";
        out << "x = 120\ny = 100\nwidth = 600\nfontFamily = \"Noto Sans\"\nfontSize = 20\ncolor = \"#e5c07b\"\n";
        startRoomFile.close();
    }

    statusBar()->showMessage("Nuova storia '" + title + "' creata! Avvio in corso...", 4000);
    startStory(storyId);
}

void MainWindow::selectStory()
{
    QSet<QString> uniqueIds;

    QDir resRoot(":/stories");
    for (const QString &dir : resRoot.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) uniqueIds.insert(dir);

    QString diskStoriesRoot = StoryLoader::storiesRootPath();
    QDir diskDir(diskStoriesRoot);
    if (diskDir.exists()) {
        for (const QString &dir : diskDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) uniqueIds.insert(dir);
    }

    statusBar()->showMessage("Cartella attiva: " + diskStoriesRoot, 5000);

    QStringList folderIds = uniqueIds.values();
    folderIds.sort();

    if (folderIds.isEmpty()) {
        ui->dialogueLabel->setText("Nessuna storia trovata.");
        return;
    }

    QStringList displayLabels;
    int currentIndex = 0;

    for (int i = 0; i < folderIds.size(); ++i) {
        const QString &id = folderIds[i];
        if (id == m_currentStoryId) currentIndex = i;

        StoryLoader tempLoader(id);
        QJsonObject manifest = tempLoader.loadManifest();
        QString title = manifest["title"].toString(id);
        QString author = manifest["author"].toString();
        displayLabels.append(author.isEmpty() ? title : QString("%1 (di %2)").arg(title, author));
    }
    bool ok = false;
    QString chosenLabel = QInputDialog::getItem(this, "Seleziona Avventura", "Scegli la storia da avviare:", displayLabels, currentIndex, false, &ok);
    if (ok && !chosenLabel.isEmpty()) {
        int chosenIndex = displayLabels.indexOf(chosenLabel);
        if (chosenIndex >= 0) startStory(folderIds[chosenIndex]);
    }
}
#endif
void MainWindow::startStory(const QString &storyId)
{
    m_currentStoryId = storyId;
    QSettings settings("MisteryEngine", "EditorConfig");
    settings.setValue("lastStory", storyId);

    m_loader = StoryLoader(storyId);
    m_state = GameState();
    m_selectedItemId.clear();
    ui->inventoryList->clear();

    QJsonObject manifest = m_loader.loadManifest();
    setWindowTitle(manifest["title"].toString("Mistery Engine"));

    m_charactersData = m_loader.loadCharacters();
    m_itemsData = m_loader.loadItems();

    loadRoom(manifest["startRoom"].toString("studio"));
}

void MainWindow::saveGame()
{
    if (m_state.saveToDisk(m_currentStoryId)) {
        ui->dialogueLabel->setText("Partita salvata con successo!");
    } else {
        ui->dialogueLabel->setText("Errore durante il salvataggio della partita.");
    }
}

void MainWindow::loadGame()
{
    if (m_state.loadFromDisk(m_currentStoryId)) {
        m_selectedItemId.clear();
        rebuildInventoryUi();
        loadRoom(m_state.currentRoom());
        ui->dialogueLabel->setText("Partita caricata!");
    } else {
        ui->dialogueLabel->setText("Nessun salvataggio trovato.");
    }
}

void MainWindow::rebuildInventoryUi()
{
    ui->inventoryList->clear();
    for (const QString &itemId : m_state.collectedItems()) {
        QJsonObject itemInfo = m_itemsData[itemId].toObject();
        QString name = itemInfo["name"].toString(itemId);

        QPixmap icon;
        QString iconPath = itemInfo["icon"].toString();
        if (!iconPath.isEmpty()) icon.load(m_loader.assetPath(iconPath));
        if (icon.isNull()) {
            icon = QPixmap(32, 32);
            icon.fill(QColor(itemInfo["color"].toString("#e5c07b")));
        }
        addToInventory(itemId, name, icon);
    }
}

void MainWindow::grantItem(const QString &itemId)
{
    if (itemId.isEmpty() || m_state.isCollected(itemId)) return;
    m_state.collectItem(itemId);
    rebuildInventoryUi();
}

void MainWindow::onInventoryContextMenu(const QPoint &pos)
{
    QListWidgetItem *targetItem = ui->inventoryList->itemAt(pos);
    if (!targetItem) return;

    QString targetId = targetItem->data(Qt::UserRole).toString();
    QMenu menu(this);

    QAction *examineAct = menu.addAction("Esamina " + targetItem->text());
    connect(examineAct, &QAction::triggered, this, [this, targetItem, targetId]() {
        QString desc = m_itemsData[targetId].toObject()["description"].toString("Nessun dettaglio particolare.");
        ui->dialogueLabel->setText("<b>" + targetItem->text() + ":</b> " + desc);
    });

    QAction *selectAct = menu.addAction("Seleziona oggetto");
    connect(selectAct, &QAction::triggered, this, [this, targetItem, targetId]() {
        ui->inventoryList->setCurrentItem(targetItem);
        m_selectedItemId = targetId;
        ui->dialogueLabel->setText("Oggetto selezionato: " + targetItem->text());
    });

    if (!m_selectedItemId.isEmpty() && m_selectedItemId != targetId) {
        QString selectedName = m_itemsData[m_selectedItemId].toObject()["name"].toString(m_selectedItemId);
        QAction *combineAct = menu.addAction("Combina " + selectedName + " con " + targetItem->text());

        connect(combineAct, &QAction::triggered, this, [this, targetId]() {
            QJsonObject combos = m_itemsData["combinations"].toObject();
            QString key1 = m_selectedItemId + "+" + targetId;
            QString key2 = targetId + "+" + m_selectedItemId;
            QJsonObject comboObj = combos.contains(key1) ? combos[key1].toObject() : combos[key2].toObject();

            if (comboObj.isEmpty()) {
                ui->dialogueLabel->setText("Non sembra possibile combinarli insieme.");
                return;
            }

            QString resultId = comboObj["result"].toString();
            if (comboObj["consume"].toBool(true)) {
                m_state.removeItem(m_selectedItemId);
                m_state.removeItem(targetId);
                m_selectedItemId.clear();
            }

            grantItem(resultId);
            ui->dialogueLabel->setText(comboObj["message"].toString("Oggetti combinati!"));
        });
    }

    menu.exec(ui->inventoryList->mapToGlobal(pos));
}

void MainWindow::addToInventory(const QString &id, const QString &name, const QPixmap &icon)
{
    QListWidgetItem *item = new QListWidgetItem(QIcon(icon), name);
    item->setData(Qt::UserRole, id);
    ui->inventoryList->addItem(item);
}

void MainWindow::clearChoices()
{
    QLayoutItem *child;
    while ((child = m_choicesLayout->takeAt(0)) != nullptr) {
        if (child->widget()) delete child->widget();
        delete child;
    }
}

void MainWindow::showDialogueNode(const QString &characterId, const QString &nodeId)
{
    clearChoices();
    if (nodeId == "end") {
        ui->dialogueLabel->setText("Conversazione terminata.");
        return;
    }

    QJsonObject charObj = m_charactersData[characterId].toObject();
    QJsonObject nodes = charObj["nodes"].toObject();
    QJsonObject nodeObj = nodes[nodeId].toObject();

    QString charName = charObj["name"].toString(characterId);
    QString text = nodeObj["text"].toString("...");
    ui->dialogueLabel->setText("<b>" + charName + ":</b> " + text);

    QString flagToSet = nodeObj["setFlag"].toString();
    if (!flagToSet.isEmpty() && !m_state.hasFlag(flagToSet)) {
        m_state.setFlag(flagToSet);
        QString savedDialogue = ui->dialogueLabel->text();
        loadRoom(m_state.currentRoom());
        ui->dialogueLabel->setText(savedDialogue);
    }

    QString itemToGive = nodeObj["giveItem"].toString();
    if (!itemToGive.isEmpty()) grantItem(itemToGive);

    QJsonArray choices = nodeObj["choices"].toArray();
    for (const QJsonValue &val : choices) {
        QJsonObject choice = val.toObject();
        QString reqFlag = choice["requiredFlag"].toString();
        if (!reqFlag.isEmpty() && !m_state.hasFlag(reqFlag)) continue;

        QString label = choice["label"].toString("Continua");
        QString nextNode = choice["next"].toString("end");

        QPushButton *btn = new QPushButton("▸ " + label, this);
        connect(btn, &QPushButton::clicked, this, [this, characterId, nextNode]() {
            showDialogueNode(characterId, nextNode);
        });
        m_choicesLayout->addWidget(btn);
    }
}
void MainWindow::connectHotspotSignals(HotspotItem *item, const QJsonObject &fallbackObj, const QPixmap &sprite)
{
    connect(item, &HotspotItem::hovered, this, [this, item, sprite, fallbackObj](const QString &hoveredId, bool entering) {
        QJsonObject curObj = m_hotspotDataMap.value(hoveredId, fallbackObj);
        QString curName = curObj["name"].toString(hoveredId);

        if (entering) {
            m_hoveredHotspotId = hoveredId;
            m_hoveredHotspotObj = curObj;
            m_hoveredHotspotItem = item;
            m_hoveredHotspotSprite = sprite;

            if (!m_devMode) {
                if (!ui->dialogueLabel->property("isHoverPreview").toBool()) {
                    m_textBeforeHover = ui->dialogueLabel->text();
                }

                QString desc = curObj["examine"].toString();
                QString previewText = desc.isEmpty()
                                          ? QString("<b>%1</b>").arg(curName)
                                          : QString("<b>%1:</b> <span style='color:#abb2bf;'>%2</span>").arg(curName, desc);

                if (!m_selectedItemId.isEmpty() && curObj["type"].toString() != "character" && !curObj["collectible"].toBool(false)) {
                    QString selName = m_itemsData[m_selectedItemId].toObject()["name"].toString(m_selectedItemId);
                    previewText = QString("🔑 <b>Usa %1</b> su <b>%2</b>").arg(selName, curName);
                }

                ui->dialogueLabel->setProperty("isHoverPreview", true);
                ui->dialogueLabel->setText(previewText);
            }
        } else if (m_hoveredHotspotId == hoveredId) {
            m_hoveredHotspotId.clear();
            m_hoveredHotspotItem = nullptr;

            if (!m_devMode && ui->dialogueLabel->property("isHoverPreview").toBool()) {
                ui->dialogueLabel->setProperty("isHoverPreview", false);
                ui->dialogueLabel->setText(m_textBeforeHover);
            }
        }
    });

    connect(item, &HotspotItem::clicked, this, [this, item, sprite, fallbackObj](const QString &clickedId) {
        QJsonObject curObj = m_hotspotDataMap.value(clickedId, fallbackObj);

        if (m_player) {
            qreal maxRange = curObj["interactRange"].toDouble(220.0);
            QPointF targetCenter = item ? item->sceneBoundingRect().center()
                                        : QPointF(curObj["x"].toDouble(), curObj["y"].toDouble());

            if (curObj.contains("walkToPos")) {
                QJsonArray wp = curObj["walkToPos"].toArray();
                if (wp.size() >= 2) {
                    QPointF walkTarget(wp[0].toDouble(), wp[1].toDouble());
                    QList<QPointF> path = WalkboxHelper::findPath(m_currentWalkboxes, m_player->pos(), walkTarget, m_walkboxSmooth);
                    QPointF validDest = path.isEmpty() ? walkTarget : path.last();

                    if (QLineF(m_player->pos(), validDest).length() > 15.0) {
                        m_hasPendingAction = true;
                        m_pendingObj = curObj;
                        m_pendingItem = item;
                        m_pendingSprite = sprite;
                        m_player->walkPath(path);
                        return;
                    }
                }
            } else if (maxRange > 0.0 && QLineF(m_player->pos(), targetCenter).length() > maxRange) {
                QList<QPointF> path = WalkboxHelper::findPath(m_currentWalkboxes, m_player->pos(), targetCenter, m_walkboxSmooth);
                QPointF validDest = path.isEmpty() ? targetCenter : path.last();

                if (QLineF(m_player->pos(), validDest).length() > 15.0) {
                    m_hasPendingAction = true;
                    m_pendingObj = curObj;
                    m_pendingItem = item;
                    m_pendingSprite = sprite;
                    m_player->walkPath(path);
                    return;
                }
            }
        }

        executeHotspotPrimaryAction(curObj, item, sprite);
    });

    connect(item, &HotspotItem::contextMenuRequested, this, [this, item, sprite, fallbackObj](const QString &clickedId, const QPoint &globalPos) {
        QJsonObject curObj = m_hotspotDataMap.value(clickedId, fallbackObj);
        openHotspotContextMenu(curObj, item, sprite, globalPos);
    });
}


QPixmap MainWindow::applyHotspotVisuals(HotspotItem *item, const QJsonObject &obj)
{
    QString spritePath = obj["sprite"].toString();
    int frameCount = obj["frameCount"].toInt(1);
    int frameMs = obj["frameMs"].toInt(150);
    bool isInvisible = obj["invisible"].toBool(false) || obj["color"].toString() == "transparent";

    QPixmap rawSheet;
    QPixmap sprite;

    if (!spritePath.isEmpty()) {
        rawSheet.load(m_loader.assetPath(spritePath));
        if (!rawSheet.isNull()) {
            if (frameCount > 1) {
                int fw = rawSheet.width() / frameCount;
                sprite = rawSheet.copy(0, 0, fw, rawSheet.height());
            } else {
                sprite = rawSheet;
            }
            if (obj.contains("width") && obj.contains("height")) {
                sprite = sprite.scaled(obj["width"].toInt(), obj["height"].toInt(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            }
        }
    }

    if (sprite.isNull()) {
        int w = obj["width"].toInt(50);
        int h = obj["height"].toInt(50);
        sprite = QPixmap(w, h);
        sprite.fill(isInvisible ? Qt::black : QColor(obj["color"].toString("#ffffff")));
    }

    item->setPixmap(sprite);
    item->setToolTip(obj["name"].toString(obj["id"].toString()));

    if (!rawSheet.isNull() && frameCount > 1) {
        item->setupSpriteAnimation(rawSheet, frameCount, frameMs, obj["width"].toInt(-1), obj["height"].toInt(-1));
    }

    item->setInvisibleZone(isInvisible);
    return sprite;
}
void MainWindow::loadRoom(const QString &roomId)
{
    if (m_player) {
        m_player->stopWalking();
        m_player = nullptr;
    }

    clearChoices();
    m_hoveredHotspotId.clear();
    m_hoveredHotspotItem = nullptr;
    m_selectedEditId.clear();
    m_pendingItem = nullptr;
    m_hasPendingAction = false;

    m_hotspotOrder.clear();
    m_hotspotDataMap.clear();
    m_hotspotItemsMap.clear();
    m_devOutlinesMap.clear();

    m_textOrder.clear();
    m_textDataMap.clear();
    m_textItemsMap.clear();

    m_pressedKeys.clear();
    m_currentWalkboxes.clear();
    m_walkboxSmooth = 0;

#ifdef MISTERY_EDITOR
    if (m_editorSidebar) m_editorSidebar->clearHotspots();
    m_devRangeCircle = nullptr;
#endif

    m_state.setCurrentRoom(roomId);
    m_scene->clear();
    m_scene->setSceneRect(0, 0, 1920, 1080);

    QJsonObject roomData = m_loader.loadRoom(roomId);
    if (roomData.isEmpty()) {
        ui->dialogueLabel->setText("Errore: impossibile caricare la stanza " + roomId);
        return;
    }

    QString bgPath = roomData["background"].toString();
    QPixmap bgPixmap;
    if (!bgPath.isEmpty()) bgPixmap.load(m_loader.assetPath(bgPath));

    QGraphicsItem *bgItem = nullptr;
    if (!bgPixmap.isNull()) {
        bgItem = m_scene->addPixmap(bgPixmap.scaled(1920, 1080, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    } else {
        QString bgColor = roomData["backgroundColor"].toString("#2c313c");
        bgItem = m_scene->addRect(0, 0, 1920, 1080, QPen(Qt::NoPen), QBrush(QColor(bgColor)));
    }
    if (bgItem) bgItem->setZValue(-10000);

    m_walkboxSmooth = roomData["walkboxSmooth"].toInt(0);
    if (roomData.contains("walkboxes")) {
        for (const QJsonValue &polyVal : roomData["walkboxes"].toArray()) {
            QPolygonF poly;
            for (const QJsonValue &ptVal : polyVal.toArray()) {
                QJsonArray pt = ptVal.toArray();
                if (pt.size() >= 2) poly << QPointF(pt[0].toDouble(), pt[1].toDouble());
            }
            if (poly.size() >= 3) m_currentWalkboxes.append(poly);
        }
    } else if (roomData.contains("walkbox")) {
        QPolygonF poly;
        for (const QJsonValue &ptVal : roomData["walkbox"].toArray()) {
            QJsonArray pt = ptVal.toArray();
            if (pt.size() >= 2) poly << QPointF(pt[0].toDouble(), pt[1].toDouble());
        }
        if (poly.size() >= 3) m_currentWalkboxes.append(poly);
    }

    bool useYSorting = !m_currentWalkboxes.isEmpty() || roomData.contains("playerStart") || roomData.contains("player");

    QJsonArray hotspots = roomData["hotspots"].toArray();
    for (const QJsonValue &val : hotspots) {
        QJsonObject obj = val.toObject();
        QString id = obj["id"].toString();
        bool collectible = obj["collectible"].toBool(false);

        if (collectible && m_state.isCollected(id)) continue;

        QString reqFlag = obj["requiredFlag"].toString();
        if (!reqFlag.isEmpty() && !m_state.hasFlag(reqFlag)) continue;

        HotspotItem *item = new HotspotItem(id, QPixmap());
        QPixmap sprite = applyHotspotVisuals(item, obj);
        item->setPos(obj["x"].toInt(), obj["y"].toInt());
        if (useYSorting && !obj["flat"].toBool(false)) {
            int baseYOffset = obj["baseY"].toInt(0);
            item->setZValue(item->pos().y() + item->boundingRect().height() + baseYOffset);
        } else {
            item->setZValue(obj["flat"].toBool(false) ? -5000 : obj["z"].toInt(1));
        }

        item->setEditMode(m_devMode);
        m_scene->addItem(item);

#ifdef MISTERY_EDITOR
        registerHotspotInEditor(obj, item);
#endif
        connectHotspotSignals(item, obj, sprite);
    }

    QJsonArray texts = roomData["texts"].toArray();
    for (const QJsonValue &val : texts) createSceneTextItem(val.toObject());

    QJsonArray ps = roomData["playerStart"].toArray();
    QPointF startPos = (ps.size() >= 2) ? QPointF(ps[0].toDouble(), ps[1].toDouble()) : QPointF(960, 850);

    if (roomData.contains("playerStart") || !m_currentWalkboxes.isEmpty() || roomData.contains("player")) {
        m_player = new PlayerItem();
        QJsonObject pObj = roomData["player"].toObject();
        QString pSprite = pObj["spriteSheet"].toString("assets/sprites/detective_walk.png");
        int pFrames = pObj["frameCount"].toInt(1);
        int pMs = pObj["frameMs"].toInt(110);
        qreal pSpeed = pObj["moveSpeed"].toDouble(320.0);

        m_player->setSpriteSheet(m_loader.assetPath(pSprite), pFrames, pMs);
        m_player->setMoveSpeed(pSpeed);
        m_player->setPos(startPos);
        m_player->setZValue(startPos.y());

        m_player->onPositionChanged = [this](const QPointF &) {
            if (m_devMode || !m_hoveredHotspotId.isEmpty()) return;

            HotspotItem *nearItem = findNearestHotspot(300.0);
            if (nearItem) {
                QString nearId = m_hotspotItemsMap.key(nearItem);
                QJsonObject obj = m_hotspotDataMap.value(nearId);
                qreal maxRange = obj["interactRange"].toDouble(160.0);
                qreal dist = QLineF(m_player->pos(), nearItem->sceneBoundingRect().center()).length();

                if (maxRange > 0.0 && dist <= maxRange) {
                    QString name = obj["name"].toString(nearId);
                    QStringList actions;
                    actions << "<b>[Tasto Destro]</b> Esamina";
                    if (obj["collectible"].toBool(false)) {
                        actions << "<b>[Clic / E]</b> Raccogli";
                    } else if (obj["type"].toString() == "character") {
                        actions << "<b>[Clic / E]</b> Parla";
                    } else {
                        actions << "<b>[Clic / E]</b> Interagisci / Apri";
                    }

                    QString customVerb = obj["customVerb"].toString();
                    if (!customVerb.isEmpty()) {
                        actions << QString("<b>[F]</b> %1").arg(customVerb);
                    }

                    ui->dialogueLabel->setProperty("isProximityHint", true);
                    ui->dialogueLabel->setText(
                        QString("✨ Vicino a <b style='color:#e5c07b;'>%1</b> &nbsp;—&nbsp; %2")
                            .arg(name, actions.join(" &nbsp;|&nbsp; "))
                        );
                    return;
                }
            }

            if (ui->dialogueLabel->property("isProximityHint").toBool()) {
                ui->dialogueLabel->setProperty("isProximityHint", false);
                ui->dialogueLabel->clear();
            }
        };

        m_player->onArrived = [this]() {
            if (m_hasPendingAction) {
                m_hasPendingAction = false;
                executeHotspotPrimaryAction(m_pendingObj, m_pendingItem, m_pendingSprite);
            }
        };

        m_scene->addItem(m_player);
    }

#ifdef MISTERY_EDITOR
    if (m_walkboxEditor) {
        QPointF editorPs = roomData.contains("playerStart") ? startPos : QPointF(-1, -1);
        m_walkboxEditor->setWalkboxes(m_currentWalkboxes, m_walkboxSmooth, editorPs);
        m_walkboxEditor->setVisible(m_devMode);
    }
    if (m_editorSidebar) {
        m_editorSidebar->setWalkboxSmooth(m_walkboxSmooth);
        m_editorSidebar->refreshWalkboxList(m_currentWalkboxes.size());
    }
    refreshEditorRoomsCombo();
#endif

    QTimer::singleShot(0, this, [this]() {
        if (m_scene) ui->graphicsView->fitInView(m_scene->sceneRect(), Qt::IgnoreAspectRatio);
    });
}

void MainWindow::openHotspotContextMenu(const QJsonObject &obj, HotspotItem *item, const QPixmap &sprite, const QPoint &globalPos)
{
    QMenu menu(this);
    QString type = obj["type"].toString();
    bool collectible = obj["collectible"].toBool(false);

    QAction *examineAct = menu.addAction("Esamina");
    connect(examineAct, &QAction::triggered, this, [this, obj]() {
        clearChoices();
        QString desc = obj["examine"].toString();
        if (desc.isEmpty()) desc = "E' " + obj["name"].toString("qualcosa di interessante") + ".";
        ui->dialogueLabel->setText(desc);
    });

    if (type == "character") {
        QAction *talkAct = menu.addAction("Parla");
        connect(talkAct, &QAction::triggered, this, [this, obj]() {
            showDialogueNode(obj["characterId"].toString(), "start");
        });
    } else if (collectible) {
        QAction *takeAct = menu.addAction("Raccogli");
        connect(takeAct, &QAction::triggered, this, [this, obj, item, sprite]() {
            executeHotspotPrimaryAction(obj, item, sprite);
        });
    } else {
        QString actionLabel = obj["targetRoom"].toString().isEmpty() ? "Interagisci / Apri" : "Entra / Vai";
        QAction *useAct = menu.addAction(actionLabel);
        connect(useAct, &QAction::triggered, this, [this, obj, item, sprite]() {
            executeHotspotPrimaryAction(obj, item, sprite);
        });
    }

    if (!m_selectedItemId.isEmpty()) {
        QString itemName = m_itemsData[m_selectedItemId].toObject()["name"].toString(m_selectedItemId);
        QAction *useItemAct = menu.addAction("Usa " + itemName);
        connect(useItemAct, &QAction::triggered, this, [this, obj, item, sprite]() {
            executeHotspotPrimaryAction(obj, item, sprite);
        });
    }

    menu.exec(globalPos);
}

void MainWindow::executeHotspotPrimaryAction(const QJsonObject &obj, HotspotItem *item, const QPixmap &sprite)
{
    ui->dialogueLabel->setProperty("isHoverPreview", false);
    QString clickedId = obj["id"].toString();

    if (m_player && item) {
        qreal maxRange = obj["interactRange"].toDouble(220.0);
        if (maxRange > 0.0) {
            QPointF targetCenter = item->sceneBoundingRect().center();
            qreal dist = QLineF(m_player->pos(), targetCenter).length();
            if (dist > maxRange + 25.0) { // +25px di tolleranza per i bordi della walkbox
                QString objName = obj["name"].toString(clickedId);
                ui->dialogueLabel->setText(QString("Sei troppo lontano da <b>%1</b>. Avvicinati per interagire o raccogliere.").arg(objName));
                return;
            }
        }
    }


    if (obj["type"].toString() == "character") {
        showDialogueNode(obj["characterId"].toString(), "start");
        return;
    }

    clearChoices();

    if (obj["collectible"].toBool(false)) {
        m_state.collectItem(clickedId);
        ui->dialogueLabel->setText(obj["dialogue"].toString());
        addToInventory(clickedId, obj["name"].toString(), sprite);
        if (item) QTimer::singleShot(0, item, [item]() { item->hide(); });
        return;
    }

    QString unlockFlag = clickedId + "_unlocked";
    bool isUnlocked = m_state.hasFlag(unlockFlag);

    if (!isUnlocked) {
        QString singleReq = obj["requiredItem"].toString();
        QJsonArray multiReq = obj["requiredItems"].toArray();

        if (singleReq.isEmpty() && multiReq.isEmpty()) {
            isUnlocked = true;
        } else if (!singleReq.isEmpty()) {
            isUnlocked = (m_selectedItemId == singleReq);
        } else {
            isUnlocked = true;
            for (const QJsonValue &reqVal : multiReq) {
                if (!m_state.isCollected(reqVal.toString())) {
                    isUnlocked = false;
                    break;
                }
            }
        }
    }

    if (isUnlocked) {
        bool wasAlreadyUnlocked = m_state.hasFlag(unlockFlag);
        m_state.setFlag(unlockFlag);
        ui->dialogueLabel->setText(obj["dialogueUnlocked"].toString());

        if (!wasAlreadyUnlocked) {
            if (obj["consumeItem"].toBool(false) && !m_selectedItemId.isEmpty()) {
                m_state.removeItem(m_selectedItemId);
                m_selectedItemId.clear();
                rebuildInventoryUi();
            }
            QString rewardItem = obj["giveItem"].toString();
            if (!rewardItem.isEmpty()) grantItem(rewardItem);
        }

        if (obj["startBoiling"].toBool(false)) startBoilingProcess(obj);

        if (obj["refreshRoom"].toBool(false)) {
            QTimer::singleShot(0, this, [this]() { loadRoom(m_state.currentRoom()); });
            return;
        }

        QString targetRoom = obj["targetRoom"].toString();
        if (!targetRoom.isEmpty()) {
            QTimer::singleShot(0, this, [this, targetRoom]() { loadRoom(targetRoom); });
        }
    } else {
        ui->dialogueLabel->setText(obj["dialogueLocked"].toString());
    }
}

void MainWindow::startBoilingProcess(const QJsonObject &triggerObj)
{
    m_activeBoilObj = triggerObj;
    m_currentTemp = 20;
    m_tempBar->setValue(20);
    m_tempLabel->setText("20 °C");
    m_tempLabel->setStyleSheet("font-weight: bold; color: #f0f0f0; border: none;");
    m_tempPanel->show();
    m_boilTimer->start();
}

#ifdef MISTERY_EDITOR
void MainWindow::exportStandaloneBuild()
{
    QDir projectDir(QFileInfo(m_loader.sourceStoryPath()).absolutePath());
    projectDir.cdUp();

    QString proPath = projectDir.filePath("MisteryEngine.pro");
    if (!QFile::exists(proPath)) {
        statusBar()->showMessage("File MisteryEngine.pro non trovato.", 4000);
        return;
    }

    QString qrcPath = projectDir.filePath(QString("standalone_%1.qrc").arg(m_currentStoryId));
    if (!m_loader.exportStandaloneQrc(qrcPath)) {
        statusBar()->showMessage("Errore nella generazione del file .qrc!", 4000);
        return;
    }

    QString buildDir = projectDir.filePath(QString("build_standalone_%1").arg(m_currentStoryId));
    QDir().mkpath(buildDir);

    QString cmdInfo = "File risorse generato:\n" + qrcPath +
                      "\n\nPer compilare l'eseguibile standalone unico esegui da terminale:\n\n" +
                      "cd \"" + buildDir + "\" && qmake \"" + proPath + "\" STANDALONE_STORY=" + m_currentStoryId + " RELEASE_BUILD=1 && make -j4";

    QDialog dlg(this);
    dlg.setWindowTitle("Esporta Eseguibile Standalone");
    dlg.setStyleSheet(this->styleSheet());
    dlg.resize(620, 260);

    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    QTextEdit *infoEdit = new QTextEdit(&dlg);
    infoEdit->setReadOnly(true);
    infoEdit->setPlainText(cmdInfo);
    lay->addWidget(infoEdit);

    QDialogButtonBox btns(QDialogButtonBox::Ok, &dlg);
    connect(&btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    lay->addWidget(&btns);
    dlg.exec();
}
#endif
void MainWindow::loadKeyBindings()
{
    QSettings s("MisteryEngine", "Controls");
    m_keyUp       = s.value("keyUp", int(Qt::Key_Up)).toInt();
    m_keyDown     = s.value("keyDown", int(Qt::Key_Down)).toInt();
    m_keyLeft     = s.value("keyLeft", int(Qt::Key_Left)).toInt();
    m_keyRight    = s.value("keyRight", int(Qt::Key_Right)).toInt();
    m_keyInteract = s.value("keyInteract", int(Qt::Key_E)).toInt();
}

void MainWindow::updatePlayerKeyboardMovement()
{
    if (!m_player || m_devMode) return;

    qreal dx = 0.0;
    qreal dy = 0.0;
    if (m_pressedKeys.contains(m_keyLeft)  || m_pressedKeys.contains(Qt::Key_A)) dx -= 1.0;
    if (m_pressedKeys.contains(m_keyRight) || m_pressedKeys.contains(Qt::Key_D)) dx += 1.0;
    if (m_pressedKeys.contains(m_keyUp)    || m_pressedKeys.contains(Qt::Key_W)) dy -= 1.0;
    if (m_pressedKeys.contains(m_keyDown)  || m_pressedKeys.contains(Qt::Key_S)) dy += 1.0;

    if (!qFuzzyIsNull(dx) || !qFuzzyIsNull(dy)) {
        m_hasPendingAction = false;
    }
    m_player->setInputDirection(QPointF(dx, dy), m_currentWalkboxes, m_walkboxSmooth);

}

HotspotItem *MainWindow::findNearestHotspot(qreal maxDistance) const
{
    if (!m_player) return nullptr;

    QPointF pPos = m_player->pos();
    HotspotItem *best = nullptr;
    qreal bestDist = maxDistance;

    for (auto it = m_hotspotItemsMap.constBegin(); it != m_hotspotItemsMap.constEnd(); ++it) {
        HotspotItem *item = it.value();
        if (!item || !item->isVisible()) continue;
        QPointF center = item->sceneBoundingRect().center();
        qreal dist = QLineF(pPos, center).length();
        if (dist < bestDist) {
            bestDist = dist;
            best = item;
        }
    }
    return best;
}

void MainWindow::openKeyBindingsDialog()
{
    QDialog dlg(this);
    dlg.setWindowTitle("Configura Comandi Tastiera");
    dlg.setStyleSheet(this->styleSheet());
    dlg.setMinimumWidth(380);

    QFormLayout form(&dlg);
    auto *upEdit    = new QKeySequenceEdit(QKeySequence(m_keyUp), &dlg);
    auto *downEdit  = new QKeySequenceEdit(QKeySequence(m_keyDown), &dlg);
    auto *leftEdit  = new QKeySequenceEdit(QKeySequence(m_keyLeft), &dlg);
    auto *rightEdit = new QKeySequenceEdit(QKeySequence(m_keyRight), &dlg);
    auto *actEdit   = new QKeySequenceEdit(QKeySequence(m_keyInteract), &dlg);

    upEdit->setMaximumSequenceLength(1);
    downEdit->setMaximumSequenceLength(1);
    leftEdit->setMaximumSequenceLength(1);
    rightEdit->setMaximumSequenceLength(1);
    actEdit->setMaximumSequenceLength(1);

    form.addRow("Cammina Su (oltre a W):", upEdit);
    form.addRow("Cammina Giù (oltre a S):", downEdit);
    form.addRow("Cammina Sinistra (oltre a A):", leftEdit);
    form.addRow("Cammina Destra (oltre a D):", rightEdit);
    form.addRow("Interagisci (oltre a Spazio):", actEdit);

    QDialogButtonBox btns(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&btns);
    connect(&btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(&btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        auto extractKey = [](QKeySequenceEdit *e, int fallback) {
            return e->keySequence().isEmpty() ? fallback : e->keySequence()[0].key();
        };
        m_keyUp       = extractKey(upEdit, m_keyUp);
        m_keyDown     = extractKey(downEdit, m_keyDown);
        m_keyLeft     = extractKey(leftEdit, m_keyLeft);
        m_keyRight    = extractKey(rightEdit, m_keyRight);
        m_keyInteract = extractKey(actEdit, m_keyInteract);

        QSettings s("MisteryEngine", "Controls");
        s.setValue("keyUp", m_keyUp);
        s.setValue("keyDown", m_keyDown);
        s.setValue("keyLeft", m_keyLeft);
        s.setValue("keyRight", m_keyRight);
        s.setValue("keyInteract", m_keyInteract);
    }
}
void MainWindow::keyReleaseEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        event->accept();
        return;
    }

    int k = event->key();
    if (m_pressedKeys.remove(k)) {
        updatePlayerKeyboardMovement();
        event->accept();
        return;
    }

    QMainWindow::keyReleaseEvent(event);
}






