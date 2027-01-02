#include "hotspotpropertiesdialog.h"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QFile>

HotspotPropertiesDialog::HotspotPropertiesDialog(const QString &hotspotId,
                                                 const QJsonObject &hotspotData,
                                                 const QJsonObject &itemsData,
                                                 const QStringList &otherHotspotIds,
                                                 const StoryLoader &loader,
                                                 QWidget *parent)
    : QDialog(parent)
    , m_hotspotId(hotspotId)
    , m_obj(hotspotData)
    , m_loader(loader)
{
    setWindowTitle("Proprieta e Azioni: " + hotspotId);
    if (parent) setStyleSheet(parent->styleSheet());
    setMinimumWidth(480);

    QFormLayout *form = new QFormLayout(this);

    m_nameEdit = new QLineEdit(m_obj["name"].toString(hotspotId), this);
    m_examineEdit = new QLineEdit(m_obj["examine"].toString(), this);
    m_examineEdit->setPlaceholderText("Descrizione quando passi il mouse o esamini...");

    QHBoxLayout *spriteRow = new QHBoxLayout();
    m_spriteEdit = new QLineEdit(m_obj["sprite"].toString(), this);
    m_spriteEdit->setPlaceholderText("opzionale: assets/aspetto.png");
    QPushButton *browseSpriteBtn = new QPushButton("Sfoglia...", this);
    spriteRow->addWidget(m_spriteEdit);
    spriteRow->addWidget(browseSpriteBtn);

    connect(browseSpriteBtn, &QPushButton::clicked, this, [this]() {
        QString file = QFileDialog::getOpenFileName(this, "Scegli Immagine PNG", QDir::homePath(), "Immagini (*.png *.jpg *.jpeg *.webp)");
        if (!file.isEmpty()) {
            QFileInfo fi(file);
            QString destDir = m_loader.sourceStoryPath() + "/assets";
            QDir().mkpath(destDir);
            QString destPath = destDir + "/" + fi.fileName();
            if (file != destPath) {
                QFile::remove(destPath);
                QFile::copy(file, destPath);
            }
            m_spriteEdit->setText("assets/" + fi.fileName());
            m_invisibleCheck->setChecked(false);
        }
    });

    m_invisibleCheck = new QCheckBox("Zona invisibile (sopra elemento dello sfondo)", this);
    bool isInv = m_obj["invisible"].toBool(false) || m_obj["color"].toString() == "transparent";
    m_invisibleCheck->setChecked(isInv);

    QHBoxLayout *sizeRow = new QHBoxLayout();
    m_widthSpin = new QSpinBox(this);
    m_widthSpin->setRange(10, 1920);
    m_widthSpin->setValue(m_obj["width"].toInt(100));
    m_heightSpin = new QSpinBox(this);
    m_heightSpin->setRange(10, 1080);
    m_heightSpin->setValue(m_obj["height"].toInt(100));
    sizeRow->addWidget(m_widthSpin);
    sizeRow->addWidget(m_heightSpin);

    m_reqItemCombo = new QComboBox(this);
    m_reqItemCombo->addItem("(Nessuno - sempre accessibile)", "");
    for (auto it = itemsData.begin(); it != itemsData.end(); ++it) {
        if (it.key() == "combinations") continue;
        QString itemName = it.value().toObject()["name"].toString(it.key());
        m_reqItemCombo->addItem(QString("%1 [%2]").arg(itemName, it.key()), it.key());
    }
    int reqIdx = m_reqItemCombo->findData(m_obj["requiredItem"].toString());
    if (reqIdx >= 0) m_reqItemCombo->setCurrentIndex(reqIdx);

    m_giveItemCombo = new QComboBox(this);
    m_giveItemCombo->addItem("(Nessun oggetto premio)", "");
    for (auto it = itemsData.begin(); it != itemsData.end(); ++it) {
        if (it.key() == "combinations") continue;
        QString itemName = it.value().toObject()["name"].toString(it.key());
        m_giveItemCombo->addItem(QString("%1 [%2]").arg(itemName, it.key()), it.key());
    }
    int giveIdx = m_giveItemCombo->findData(m_obj["giveItem"].toString());
    if (giveIdx >= 0) m_giveItemCombo->setCurrentIndex(giveIdx);

    m_targetRoomCombo = new QComboBox(this);
    m_targetRoomCombo->setEditable(true);
    m_targetRoomCombo->addItem("(Nessun cambio stanza)", "");
    QDir roomsDir(m_loader.sourceStoryPath() + "/rooms");
    for (const QString &file : roomsDir.entryList(QStringList() << "*.toml", QDir::Files)) {
        QString rId = file.left(file.length() - 5);
        m_targetRoomCombo->addItem(rId, rId);
    }
    QString curTarget = m_obj["targetRoom"].toString();
    int roomIdx = m_targetRoomCombo->findData(curTarget);
    if (roomIdx >= 0) m_targetRoomCombo->setCurrentIndex(roomIdx);
    else if (!curTarget.isEmpty()) m_targetRoomCombo->setEditText(curTarget);

    m_reqFlagCombo = new QComboBox(this);
    m_reqFlagCombo->setEditable(true);
    m_reqFlagCombo->addItem("(Sempre visibile)", "");
    for (const QString &otherId : otherHotspotIds) {
        if (otherId != hotspotId) {
            m_reqFlagCombo->addItem(otherId + "_unlocked", otherId + "_unlocked");
        }
    }
    QString curFlag = m_obj["requiredFlag"].toString();
    int flagIdx = m_reqFlagCombo->findData(curFlag);
    if (flagIdx >= 0) m_reqFlagCombo->setCurrentIndex(flagIdx);
    else if (!curFlag.isEmpty()) m_reqFlagCombo->setEditText(curFlag);

    m_consumeCheck = new QCheckBox("Consuma l'oggetto richiesto dopo l'uso (consumeItem)", this);
    m_consumeCheck->setChecked(m_obj["consumeItem"].toBool(false));

    m_refreshCheck = new QCheckBox("Ricarica subito la stanza dopo l'azione (refreshRoom)", this);
    m_refreshCheck->setChecked(m_obj["refreshRoom"].toBool(false));

    m_lockedEdit = new QLineEdit(m_obj["dialogueLocked"].toString(), this);
    m_lockedEdit->setPlaceholderText("Messaggio se manca l'oggetto richiesto...");

    m_unlockedEdit = new QLineEdit(
        m_obj["collectible"].toBool(false) ? m_obj["dialogue"].toString() : m_obj["dialogueUnlocked"].toString(),
        this
        );
    m_unlockedEdit->setPlaceholderText("Messaggio quando raccogli o sblocchi...");

    m_interactRangeSpin = new QSpinBox(this);
    m_interactRangeSpin->setRange(0, 1500);
    m_interactRangeSpin->setSingleStep(10);
    m_interactRangeSpin->setSuffix(" px");
    m_interactRangeSpin->setValue(m_obj["interactRange"].toInt(160));

    m_customVerbEdit = new QLineEdit(m_obj["customVerb"].toString(), this);
    m_customVerbEdit->setPlaceholderText("es. Spingi / Tira / Scuoti (tasto F)");

    m_customResultEdit = new QLineEdit(m_obj["customDialogue"].toString(), this);
    m_customResultEdit->setPlaceholderText("Messaggio quando esegui l'azione extra...");

    QHBoxLayout *moveRow = new QHBoxLayout();
    m_customMoveXSpin = new QSpinBox(this);
    m_customMoveXSpin->setRange(-1000, 1000);
    m_customMoveXSpin->setPrefix("dX: ");
    m_customMoveXSpin->setValue(m_obj["customMoveX"].toInt(0));

    m_customMoveYSpin = new QSpinBox(this);
    m_customMoveYSpin->setRange(-1000, 1000);
    m_customMoveYSpin->setPrefix("dY: ");
    m_customMoveYSpin->setValue(m_obj["customMoveY"].toInt(0));
    moveRow->addWidget(m_customMoveXSpin);
    moveRow->addWidget(m_customMoveYSpin);

    form->addRow("Nome visibile:", m_nameEdit);
    form->addRow("Aspetto PNG:", spriteRow);
    form->addRow("", m_invisibleCheck);
    form->addRow("Larghezza / Altezza:", sizeRow);

    m_frameCountSpin = new QSpinBox(this);
    m_frameCountSpin->setRange(1, 64);
    m_frameCountSpin->setValue(m_obj["frameCount"].toInt(1));

    m_frameMsSpin = new QSpinBox(this);
    m_frameMsSpin->setRange(30, 5000);
    m_frameMsSpin->setSingleStep(50);
    m_frameMsSpin->setValue(m_obj["frameMs"].toInt(150));

    form->addRow("Fotogrammi (1=statico):", m_frameCountSpin);
    form->addRow("Velocita frame (ms):", m_frameMsSpin);
    form->addRow("Raggio interazione:", m_interactRangeSpin);

    form->addRow("Esamina (examine):", m_examineEdit);
    form->addRow("Richiede oggetto:", m_reqItemCombo);
    form->addRow("Consegna oggetto:", m_giveItemCombo);
    form->addRow("Vai alla stanza:", m_targetRoomCombo);
    form->addRow("Appare dopo flag:", m_reqFlagCombo);
    form->addRow("", m_consumeCheck);
    form->addRow("", m_refreshCheck);
    form->addRow("Testo bloccato:", m_lockedEdit);
    form->addRow("Testo successo:", m_unlockedEdit);
    form->addRow("Azione Extra [Tasto F]:", m_customVerbEdit);
    form->addRow("Messaggio Azione Extra:", m_customResultEdit);
    form->addRow("Sposta oggetto di (px):", moveRow);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}
QJsonObject HotspotPropertiesDialog::updatedData() const
{
    QJsonObject result = m_obj;
    if (m_nameEdit) result["name"] = m_nameEdit->text().trimmed();
    if (m_widthSpin) result["width"] = m_widthSpin->value();
    if (m_heightSpin) result["height"] = m_heightSpin->value();

    auto setOrRemoveStr = [&result](const QString &key, const QString &val) {
        if (val.trimmed().isEmpty()) result.remove(key);
        else result[key] = val.trimmed();
    };

    if (m_invisibleCheck && m_invisibleCheck->isChecked()) {
        result["invisible"] = true;
        result["color"] = "transparent";
        result.remove("sprite");
    } else {
        result.remove("invisible");
        if (result["color"].toString() == "transparent") result.remove("color");
        if (m_spriteEdit) setOrRemoveStr("sprite", m_spriteEdit->text());
    }

    if (m_examineEdit) setOrRemoveStr("examine", m_examineEdit->text());
    if (m_reqItemCombo) setOrRemoveStr("requiredItem", m_reqItemCombo->currentData().toString());
    if (m_giveItemCombo) setOrRemoveStr("giveItem", m_giveItemCombo->currentData().toString());

    if (m_targetRoomCombo) {
        QString chosenRoom = m_targetRoomCombo->currentData().toString();
        if (chosenRoom.isEmpty() && m_targetRoomCombo->currentIndex() != 0) {
            chosenRoom = m_targetRoomCombo->currentText();
        }
        setOrRemoveStr("targetRoom", chosenRoom);
    }

    if (m_reqFlagCombo) {
        QString chosenFlag = m_reqFlagCombo->currentData().toString();
        if (chosenFlag.isEmpty() && m_reqFlagCombo->currentIndex() != 0) {
            chosenFlag = m_reqFlagCombo->currentText();
        }
        setOrRemoveStr("requiredFlag", chosenFlag);
    }

    if (m_consumeCheck && m_consumeCheck->isChecked()) result["consumeItem"] = true;
    else result.remove("consumeItem");

    if (m_refreshCheck && m_refreshCheck->isChecked()) result["refreshRoom"] = true;
    else result.remove("refreshRoom");

    if (m_lockedEdit) setOrRemoveStr("dialogueLocked", m_lockedEdit->text());
    if (m_unlockedEdit) {
        if (result["collectible"].toBool(false)) {
            setOrRemoveStr("dialogue", m_unlockedEdit->text());
        } else {
            setOrRemoveStr("dialogueUnlocked", m_unlockedEdit->text());
        }
    }

    if (m_frameCountSpin && m_frameMsSpin && m_frameCountSpin->value() > 1) {
        result["frameCount"] = m_frameCountSpin->value();
        result["frameMs"] = m_frameMsSpin->value();
    } else {
        result.remove("frameCount");
        result.remove("frameMs");
    }

    if (m_interactRangeSpin) {
        int rangeVal = m_interactRangeSpin->value();
        if (rangeVal != 160) result["interactRange"] = rangeVal;
        else result.remove("interactRange");
    }

    if (m_customVerbEdit) setOrRemoveStr("customVerb", m_customVerbEdit->text());
    if (m_customResultEdit) setOrRemoveStr("customDialogue", m_customResultEdit->text());
    if (m_customMoveXSpin && m_customMoveXSpin->value() != 0) result["customMoveX"] = m_customMoveXSpin->value();
    else result.remove("customMoveX");
    if (m_customMoveYSpin && m_customMoveYSpin->value() != 0) result["customMoveY"] = m_customMoveYSpin->value();
    else result.remove("customMoveY");

    return result;
}

