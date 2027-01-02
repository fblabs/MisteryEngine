#pragma once
#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QVBoxLayout>
#include <QListWidget>
#include <QLabel>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QResizeEvent>
#include <QShowEvent>
#include <QKeyEvent>
#include <QEvent>
#include <QProgressBar>
#include <QTimer>
#include <QPolygonF>
#include "storyloader.h"
#include "gamestate.h"
#include "hotspotitem.h"
#include "playeritem.h"
#include "walkboxhelper.h"
#include <QSet>
#include <QList>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class EditorSidebar;
class WalkboxEditor;
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;


private:
    void setupTheme();
    void setupMenu();
    void createSceneTextItem(const QJsonObject &obj);
    void handleTextLink(const QString &target);
    void startStory(const QString &storyId);
    void saveGame();
    void loadGame();
    void rebuildInventoryUi();
    void grantItem(const QString &itemId);
    void onInventoryContextMenu(const QPoint &pos);
    void loadRoom(const QString &roomId);
    void addToInventory(const QString &id, const QString &name, const QPixmap &icon);
    void showDialogueNode(const QString &characterId, const QString &nodeId);
    void clearChoices();
    void connectHotspotSignals(HotspotItem *item, const QJsonObject &fallbackObj, const QPixmap &sprite);
    QPixmap applyHotspotVisuals(HotspotItem *item, const QJsonObject &obj);
    void openHotspotContextMenu(const QJsonObject &obj, HotspotItem *item, const QPixmap &sprite, const QPoint &globalPos);
    void executeHotspotPrimaryAction(const QJsonObject &obj, HotspotItem *item, const QPixmap &sprite);
    void startBoilingProcess(const QJsonObject &triggerObj);

    void loadKeyBindings();
    void openKeyBindingsDialog();
    void updatePlayerKeyboardMovement();
    HotspotItem *findNearestHotspot(qreal maxDistance = 160.0) const;

    int m_keyUp = Qt::Key_Up;
    int m_keyDown = Qt::Key_Down;
    int m_keyLeft = Qt::Key_Left;
    int m_keyRight = Qt::Key_Right;
    int m_keyInteract = Qt::Key_E;
    QSet<int> m_pressedKeys;


#ifdef MISTERY_EDITOR
    void setupEditorDock();
    void updateEditorSelection(const QString &hotspotId);
    void registerHotspotInEditor(const QJsonObject &obj, HotspotItem *item);
    void editHotspotPropertiesDialog(const QString &hotspotId);
    void openItemsCatalogDialog();
    void openCharactersEditorDialog();
    void addTextBoxDialog();
    void createNewStory();
    void selectStory();
    void exportStandaloneBuild();
    void refreshEditorRoomsCombo();
    void openRoomSettingsDialog(bool createNew);
    void addHotspotDialog();
    void addInvisibleZoneQuick();
    void duplicateSelectedHotspot();
    QGraphicsEllipseItem *m_devRangeCircle = nullptr;

#endif

    WalkboxEditor *m_walkboxEditor = nullptr;

    EditorSidebar *m_editorSidebar = nullptr;
    QWidget *m_tempPanel = nullptr;
    QProgressBar *m_tempBar = nullptr;
    QLabel *m_tempLabel = nullptr;
    QTimer *m_boilTimer = nullptr;
    int m_currentTemp = 20;
    QJsonObject m_activeBoilObj;
    Ui::MainWindow *ui;
    QGraphicsScene *m_scene;
    QVBoxLayout *m_choicesLayout;
    StoryLoader m_loader;
    GameState m_state;
    QString m_currentStoryId;
    QJsonObject m_charactersData;
    QJsonObject m_itemsData;
    QString m_selectedItemId;
    QString m_textBeforeHover;
    QString m_hoveredHotspotId;
    QJsonObject m_hoveredHotspotObj;
    HotspotItem *m_hoveredHotspotItem = nullptr;
    QPixmap m_hoveredHotspotSprite;

    bool m_devMode = false;
    QLabel *m_modeBadge = nullptr;
    QLabel *m_editorCoordsLabel = nullptr;
    QString m_selectedEditId;
    QStringList m_hotspotOrder;
    QMap<QString, QJsonObject> m_hotspotDataMap;
    QMap<QString, HotspotItem *> m_hotspotItemsMap;
    QMap<QString, QGraphicsRectItem *> m_devOutlinesMap;

    QStringList m_textOrder;
    QMap<QString, QJsonObject> m_textDataMap;
    QMap<QString, QGraphicsTextItem *> m_textItemsMap;

    PlayerItem *m_player = nullptr;
    QList<QPolygonF> m_currentWalkboxes;
    int m_walkboxSmooth = 0;
    bool m_hasPendingAction = false;
    QJsonObject m_pendingObj;
    HotspotItem *m_pendingItem = nullptr;
    QPixmap m_pendingSprite;
};
