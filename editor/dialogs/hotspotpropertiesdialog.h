#pragma once
#include <QDialog>
#include <QJsonObject>
#include <QLineEdit>
#include <QCheckBox>
#include <QSpinBox>
#include <QComboBox>
#include <QStringList>
#include "storyloader.h"

class HotspotPropertiesDialog : public QDialog {
    Q_OBJECT
public:
    explicit HotspotPropertiesDialog(const QString &hotspotId,
                                     const QJsonObject &hotspotData,
                                     const QJsonObject &itemsData,
                                     const QStringList &otherHotspotIds,
                                     const StoryLoader &loader,
                                     QWidget *parent = nullptr);

    QJsonObject updatedData() const;

private:
    QString m_hotspotId;
    QJsonObject m_obj;
    const StoryLoader &m_loader;

    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_examineEdit = nullptr;
    QLineEdit *m_spriteEdit = nullptr;
    QCheckBox *m_invisibleCheck = nullptr;
    QSpinBox *m_widthSpin = nullptr;
    QSpinBox *m_heightSpin = nullptr;
    QSpinBox *m_frameCountSpin = nullptr;
    QSpinBox *m_frameMsSpin = nullptr;
    QSpinBox *m_interactRangeSpin = nullptr;
    QComboBox *m_reqItemCombo = nullptr;
    QComboBox *m_giveItemCombo = nullptr;
    QComboBox *m_targetRoomCombo = nullptr;
    QComboBox *m_reqFlagCombo = nullptr;
    QCheckBox *m_consumeCheck = nullptr;
    QCheckBox *m_refreshCheck = nullptr;
    QLineEdit *m_lockedEdit = nullptr;
    QLineEdit *m_unlockedEdit = nullptr;
    QLineEdit *m_customVerbEdit = nullptr;
    QLineEdit *m_customResultEdit = nullptr;
    QSpinBox *m_customMoveXSpin = nullptr;
    QSpinBox *m_customMoveYSpin = nullptr;
};
