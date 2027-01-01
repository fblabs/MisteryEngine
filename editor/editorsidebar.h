#pragma once
#include <QDockWidget>
#include <QComboBox>
#include <QListWidget>
#include <QLabel>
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
    void setInfoText(const QString &text);
    void refreshRoomsList(const QStringList &roomIds, const QString &currentRoomId);

signals:
    void roomSelected(const QString &roomId);
    void newRoomRequested();
    void roomSettingsRequested();
    void addHotspotRequested();
    void addTextBoxRequested();
    void openItemsCatalogRequested();
    void openCharactersEditorRequested();
    void zOrderChanged(int delta);
    void removeSelectedRequested();
    void saveRoomRequested();
    void hotspotSelected(const QString &id);
    void hotspotEditRequested(const QString &id);

private:
    QComboBox *m_roomCombo = nullptr;
    QListWidget *m_hotspotList = nullptr;
    QLabel *m_coordsLabel = nullptr;
};

