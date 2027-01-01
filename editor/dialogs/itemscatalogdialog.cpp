#include "itemscatalogdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QTabWidget>
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QCheckBox>
#include <QColorDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QFile>
#include <QMessageBox>

ItemsCatalogDialog::ItemsCatalogDialog(const QJsonObject &itemsData,
                                       const StoryLoader &loader,
                                       QWidget *parent)
    : QDialog(parent)
    , m_itemsData(itemsData)
    , m_loader(loader)
{
    setWindowTitle("Catalogo Oggetti e Combinazioni (items.toml)");
    if (parent) setStyleSheet(parent->styleSheet());
    setMinimumSize(620, 440);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QTabWidget *tabs = new QTabWidget(this);

    // SCHEDA 1: GESTIONE OGGETTI INVENTARIO
    QWidget *itemsTab = new QWidget(this);
    QHBoxLayout *itemsLayout = new QHBoxLayout(itemsTab);

    QListWidget *itemsList = new QListWidget(itemsTab);
    itemsList->setMaximumWidth(200);

    QWidget *itemFormWidget = new QWidget(itemsTab);
    QFormLayout *itemForm = new QFormLayout(itemFormWidget);

    QLineEdit *idEdit = new QLineEdit(itemFormWidget);
    idEdit->setPlaceholderText("es. chiave_oro");
    QLineEdit *nameEdit = new QLineEdit(itemFormWidget);
    nameEdit->setPlaceholderText("es. Chiave d'Oro");
    QLineEdit *descEdit = new QLineEdit(itemFormWidget);
    descEdit->setPlaceholderText("Descrizione nell'inventario...");

    QHBoxLayout *colorRow = new QHBoxLayout();
    QLineEdit *colorEdit = new QLineEdit("#e5c07b", itemFormWidget);
    QPushButton *pickColorBtn = new QPushButton("Colore...", itemFormWidget);
    colorRow->addWidget(colorEdit);
    colorRow->addWidget(pickColorBtn);

    QHBoxLayout *iconRow = new QHBoxLayout();
    QLineEdit *iconEdit = new QLineEdit(itemFormWidget);
    iconEdit->setPlaceholderText("opzionale: assets/icona.png");
    QPushButton *browseIconBtn = new QPushButton("Sfoglia...", itemFormWidget);
    iconRow->addWidget(iconEdit);
    iconRow->addWidget(browseIconBtn);

    itemForm->addRow("ID univoco:", idEdit);
    itemForm->addRow("Nome:", nameEdit);
    itemForm->addRow("Descrizione:", descEdit);
    itemForm->addRow("Colore segnaposto:", colorRow);
    itemForm->addRow("Icona PNG:", iconRow);

    QHBoxLayout *itemBtnsRow = new QHBoxLayout();
    QPushButton *saveItemBtn = new QPushButton("Aggiungi / Aggiorna Oggetto", itemFormWidget);
    QPushButton *delItemBtn = new QPushButton("Elimina", itemFormWidget);
    delItemBtn->setStyleSheet("color: #e06c75;");
    itemBtnsRow->addWidget(saveItemBtn);
    itemBtnsRow->addWidget(delItemBtn);
    itemForm->addRow(itemBtnsRow);

    itemsLayout->addWidget(itemsList);
    itemsLayout->addWidget(itemFormWidget, 1);

    // SCHEDA 2: COMBINAZIONI TRA OGGETTI
    QWidget *combosTab = new QWidget(this);
    QVBoxLayout *combosLayout = new QVBoxLayout(combosTab);

    QListWidget *combosList = new QListWidget(combosTab);
    QFormLayout *comboForm = new QFormLayout();

    QComboBox *itemACombo = new QComboBox(combosTab);
    QComboBox *itemBCombo = new QComboBox(combosTab);
    QComboBox *resultCombo = new QComboBox(combosTab);
    QCheckBox *consumeComboCheck = new QCheckBox("Consuma i due oggetti originali dopo la combinazione", combosTab);
    consumeComboCheck->setChecked(true);
    QLineEdit *comboMsgEdit = new QLineEdit(combosTab);
    comboMsgEdit->setPlaceholderText("Messaggio quando vengono combinati...");

    comboForm->addRow("Primo oggetto:", itemACombo);
    comboForm->addRow("Secondo oggetto:", itemBCombo);
    comboForm->addRow("Oggetto risultante:", resultCombo);
    comboForm->addRow("", consumeComboCheck);
    comboForm->addRow("Messaggio:", comboMsgEdit);

    QHBoxLayout *comboBtnsRow = new QHBoxLayout();
    QPushButton *addComboBtn = new QPushButton("Salva Combinazione", combosTab);
    QPushButton *delComboBtn = new QPushButton("Elimina Combinazione", combosTab);
    delComboBtn->setStyleSheet("color: #e06c75;");
    comboBtnsRow->addWidget(addComboBtn);
    comboBtnsRow->addWidget(delComboBtn);

    combosLayout->addWidget(combosList);
    combosLayout->addLayout(comboForm);
    combosLayout->addLayout(comboBtnsRow);
    auto refreshUi = [=]() {
        itemsList->clear();
        itemACombo->clear();
        itemBCombo->clear();
        resultCombo->clear();

        for (auto it = m_itemsData.begin(); it != m_itemsData.end(); ++it) {
            if (it.key() == "combinations") continue;
            QString name = it.value().toObject()["name"].toString(it.key());
            itemsList->addItem(it.key());
            QString label = QString("%1 [%2]").arg(name, it.key());
            itemACombo->addItem(label, it.key());
            itemBCombo->addItem(label, it.key());
            resultCombo->addItem(label, it.key());
        }

        combosList->clear();
        QJsonObject combos = m_itemsData["combinations"].toObject();
        for (auto it = combos.begin(); it != combos.end(); ++it) {
            QString res = it.value().toObject()["result"].toString();
            QListWidgetItem *ci = new QListWidgetItem(it.key() + "  ->  " + res);
            ci->setData(Qt::UserRole, it.key());
            combosList->addItem(ci);
        }
    };

    refreshUi();

    connect(pickColorBtn, &QPushButton::clicked, this, [this, colorEdit]() {
        QColor c = QColorDialog::getColor(QColor(colorEdit->text()), this, "Scegli Colore Oggetto");
        if (c.isValid()) colorEdit->setText(c.name());
    });

    connect(browseIconBtn, &QPushButton::clicked, this, [this, iconEdit]() {
        QString file = QFileDialog::getOpenFileName(this, "Scegli Icona PNG", QDir::homePath(), "Immagini (*.png *.jpg *.webp)");
        if (!file.isEmpty()) {
            QFileInfo fi(file);
            QString destDir = m_loader.sourceStoryPath() + "/assets";
            QDir().mkpath(destDir);
            QString destPath = destDir + "/" + fi.fileName();
            if (file != destPath) {
                QFile::remove(destPath);
                QFile::copy(file, destPath);
            }
            iconEdit->setText("assets/" + fi.fileName());
        }
    });

    connect(itemsList, &QListWidget::itemClicked, this, [this, idEdit, nameEdit, descEdit, colorEdit, iconEdit](QListWidgetItem *item) {
        QString id = item->text();
        QJsonObject obj = m_itemsData[id].toObject();
        idEdit->setText(id);
        nameEdit->setText(obj["name"].toString());
        descEdit->setText(obj["description"].toString());
        colorEdit->setText(obj["color"].toString("#e5c07b"));
        iconEdit->setText(obj["icon"].toString());
    });

    connect(saveItemBtn, &QPushButton::clicked, this, [this, idEdit, nameEdit, descEdit, colorEdit, iconEdit, refreshUi]() {
        QString id = idEdit->text().trimmed().toLower().replace(" ", "_");
        if (id.isEmpty() || id == "combinations") return;

        QJsonObject obj;
        obj["name"] = nameEdit->text().trimmed().isEmpty() ? id : nameEdit->text().trimmed();
        if (!descEdit->text().trimmed().isEmpty()) obj["description"] = descEdit->text().trimmed();
        obj["color"] = colorEdit->text().trimmed().isEmpty() ? "#e5c07b" : colorEdit->text().trimmed();
        if (!iconEdit->text().trimmed().isEmpty()) obj["icon"] = iconEdit->text().trimmed();

        m_itemsData[id] = obj;
        refreshUi();
    });

    connect(delItemBtn, &QPushButton::clicked, this, [this, itemsList, idEdit, nameEdit, descEdit, iconEdit, refreshUi]() {
        if (!itemsList->currentItem()) return;
        m_itemsData.remove(itemsList->currentItem()->text());
        idEdit->clear();
        nameEdit->clear();
        descEdit->clear();
        iconEdit->clear();
        refreshUi();
    });

    connect(addComboBtn, &QPushButton::clicked, this, [this, itemACombo, itemBCombo, resultCombo, consumeComboCheck, comboMsgEdit, refreshUi]() {
        QString idA = itemACombo->currentData().toString();
        QString idB = itemBCombo->currentData().toString();
        QString res = resultCombo->currentData().toString();
        if (idA.isEmpty() || idB.isEmpty() || res.isEmpty() || idA == idB) return;

        QJsonObject combos = m_itemsData["combinations"].toObject();
        QJsonObject cObj;
        cObj["result"] = res;
        cObj["consume"] = consumeComboCheck->isChecked();
        cObj["message"] = comboMsgEdit->text().trimmed().isEmpty() ? "Oggetti combinati!" : comboMsgEdit->text().trimmed();

        combos[idA + "+" + idB] = cObj;
        m_itemsData["combinations"] = combos;
        refreshUi();
    });

    connect(delComboBtn, &QPushButton::clicked, this, [this, combosList, refreshUi]() {
        if (!combosList->currentItem()) return;
        QString key = combosList->currentItem()->data(Qt::UserRole).toString();
        QJsonObject combos = m_itemsData["combinations"].toObject();
        combos.remove(key);
        m_itemsData["combinations"] = combos;
        refreshUi();
    });

    tabs->addTab(itemsTab, "Oggetti Inventario");
    tabs->addTab(combosTab, "Combinazioni");
    mainLayout->addWidget(tabs);

    QPushButton *saveAllBtn = new QPushButton("Salva Catalogo su Disco (items.toml)", this);
    saveAllBtn->setStyleSheet("background-color: #2c4a3e; border-color: #98c379; font-weight: bold;");
    connect(saveAllBtn, &QPushButton::clicked, this, [this]() {
        if (m_loader.saveItemsToDisk(m_itemsData)) {
            accept();
        } else {
            QMessageBox::warning(this, "Errore", "Errore durante il salvataggio di items.toml!");
        }
    });

    mainLayout->addWidget(saveAllBtn);
}



