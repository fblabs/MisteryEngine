#pragma once
#include <QDockWidget>
#include <QComboBox>
#include <QListWidget>
#include <QLabel>
#include <QGroupBox>
#include <QPushButton>
#include <QSpinBox>
#include <QString>
#include <QStringList>

class EditorSidebar : public QDockWidget {
    Q_OBJECT
public:
    explicit EditorSidebar(QWidget *parent = nullptr);

    void clearHotspots();
    void addHotspotEntry(const QString &id, const QString &name);
    void updateHotspotEntryLabel(const QString &id, const QString &name);
    void removeHotspotEntry(const QString &id);
    void selectHotspot(const QString &id, int x, int y, int z);
    void clearSelection();
    void setInfoText(const QString &text);
    void refreshRoomsList(const QStringList &roomIds, const QString &currentRoomId);

    void setWalkboxSmooth(int smooth);
    void refreshWalkboxList(int count, int activeIndex = -1);
    void showSaveFeedback(bool success);

signals:
    void roomSelected(const QString &roomId);
    void newRoomRequested();
    void roomSettingsRequested();
    void openWorldMapRequested();
    void addHotspotRequested();
    void addInvisibleZoneRequested();
    void addTextBoxRequested();
    void walkboxEditRequested();
    void walkboxSmoothChanged(int smooth);
    void walkboxRemoveAtRequested(int index);
    void walkboxClearRequested();
    void openItemsCatalogRequested();
    void openCharactersEditorRequested();
    void zOrderChanged(int delta);
    void duplicateSelectedRequested();
    void removeSelectedRequested();
    void saveRoomRequested();
    void hotspotSelected(const QString &id);
    void hotspotEditRequested(const QString &id);

private:
    QComboBox *m_roomCombo = nullptr;
    QListWidget *m_hotspotList = nullptr;
    QLabel *m_coordsLabel = nullptr;
    QGroupBox *m_selectionGroup = nullptr;
    QSpinBox *m_walkboxSmoothSpin = nullptr;
    QComboBox *m_walkboxCombo = nullptr;
    QPushButton *m_removeWbBtn = nullptr;
    QPushButton *m_saveRoomBtn = nullptr;
    QString m_currentSelectedId;
};
