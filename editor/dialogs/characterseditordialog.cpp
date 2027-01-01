#include "characterseditordialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QSplitter>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QTextEdit>
#include <QListWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QCheckBox>
#include <QPushButton>
#include <QColorDialog>
#include <QInputDialog>
#include <QJsonArray>
#include <QMessageBox>
#include <QRegularExpression>
#include <QSet>

CharactersEditorDialog::CharactersEditorDialog(const QJsonObject &charactersData,
                                               const StoryLoader &loader,
                                               QWidget *parent)
    : QDialog(parent)
    , m_charactersData(charactersData)
    , m_loader(loader)
{
    setWindowTitle("Editor Dialoghi (characters.toml)");
    if (parent) setStyleSheet(parent->styleSheet());
    resize(1040, 640);
    setMinimumSize(880, 520);

    setupUi();
    refreshCharactersCombo();
}

void CharactersEditorDialog::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);

    // =========================================================================
    // BARRA SUPERIORE: PERSONAGGIO ATTIVO
    // =========================================================================
    QHBoxLayout *topBar = new QHBoxLayout();
    topBar->addWidget(new QLabel("<b>Personaggio:</b>", this));

    m_charCombo = new QComboBox(this);
    m_charCombo->setMinimumWidth(200);
    topBar->addWidget(m_charCombo);

    QPushButton *newCharBtn = new QPushButton("+ Nuovo PG", this);
    QPushButton *delCharBtn = new QPushButton("Elimina PG", this);
    delCharBtn->setStyleSheet("color: #e06c75;");
    topBar->addWidget(newCharBtn);
    topBar->addWidget(delCharBtn);

    topBar->addSpacing(16);
    topBar->addWidget(new QLabel("Nome visibile:", this));
    m_charNameEdit = new QLineEdit(this);
    m_charNameEdit->setMinimumWidth(160);
    topBar->addWidget(m_charNameEdit);

    m_charColorEdit = new QLineEdit("#61afef", this);
    m_charColorEdit->setMaximumWidth(80);
    QPushButton *colorBtn = new QPushButton("Colore", this);
    topBar->addWidget(m_charColorEdit);
    topBar->addWidget(colorBtn);

    topBar->addStretch();
    mainLayout->addLayout(topBar);

    // =========================================================================
    // CORPO CENTRALE: LISTA BATTUTE (SX) + SCHEDA EDITING INLINE (DX)
    // =========================================================================
    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);

    // Pannello Sinistro: Battute del personaggio
    QWidget *leftPanel = new QWidget(splitter);
    QVBoxLayout *leftLay = new QVBoxLayout(leftPanel);
    leftLay->setContentsMargins(0, 0, 4, 0);

    QHBoxLayout *leftHeader = new QHBoxLayout();
    leftHeader->addWidget(new QLabel("<b>Battute del Personaggio</b>", leftPanel));
    QPushButton *addNodeBtn = new QPushButton("+ Battuta", leftPanel);
    leftHeader->addWidget(addNodeBtn);
    leftLay->addLayout(leftHeader);

    m_nodesList = new QListWidget(leftPanel);
    leftLay->addWidget(m_nodesList, 1);

    // Pannello Destro: Scheda Singola Battuta + Risposte Inline
    QWidget *rightPanel = new QWidget(splitter);
    QVBoxLayout *rightLay = new QVBoxLayout(rightPanel);
    rightLay->setContentsMargins(6, 0, 0, 0);

    QHBoxLayout *nodeHeader = new QHBoxLayout();
    nodeHeader->addWidget(new QLabel("<b>ID Battuta:</b>", rightPanel));
    m_nodeIdEdit = new QLineEdit(rightPanel);
    m_nodeIdEdit->setReadOnly(true);
    m_nodeIdEdit->setMaximumWidth(180);
    nodeHeader->addWidget(m_nodeIdEdit);

    nodeHeader->addSpacing(12);
    nodeHeader->addWidget(new QLabel("Attiva Flag:", rightPanel));
    m_setFlagEdit = new QLineEdit(rightPanel);
    m_setFlagEdit->setPlaceholderText("opzionale (es. indizio_trovato)");
    nodeHeader->addWidget(m_setFlagEdit, 1);

    m_delNodeBtn = new QPushButton("Elimina Battuta", rightPanel);
    m_delNodeBtn->setStyleSheet("color: #e06c75;");
    nodeHeader->addWidget(m_delNodeBtn);
    rightLay->addLayout(nodeHeader);

    rightLay->addWidget(new QLabel("<b>Cosa dice il personaggio:</b>", rightPanel));
    m_nodeTextEdit = new QTextEdit(rightPanel);
    m_nodeTextEdit->setPlaceholderText("Scrivi qui la frase pronunciata dal personaggio...");
    m_nodeTextEdit->setMaximumHeight(95);
    rightLay->addWidget(m_nodeTextEdit);

    QHBoxLayout *choicesHeader = new QHBoxLayout();
    choicesHeader->addWidget(new QLabel("<b>Risposte possibili del Giocatore (modifica diretta nella tabella):</b>", rightPanel));
    QPushButton *addChoiceBtn = new QPushButton("+ Aggiungi Risposta", rightPanel);
    addChoiceBtn->setStyleSheet("font-weight: bold;");
    choicesHeader->addWidget(addChoiceBtn);
    rightLay->addLayout(choicesHeader);

    m_choicesTable = new QTableWidget(0, 5, rightPanel);
    m_choicesTable->setHorizontalHeaderLabels({"Testo Risposta Giocatore", "Destinazione", "Flag Richiesto", "Ramo", ""});
    m_choicesTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_choicesTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_choicesTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_choicesTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_choicesTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_choicesTable->verticalHeader()->setVisible(false);
    rightLay->addWidget(m_choicesTable, 1);

    splitter->addWidget(leftPanel);
    splitter->addWidget(rightPanel);
    splitter->setSizes({270, 750});
    mainLayout->addWidget(splitter, 1);

    // =========================================================================
    // BARRA INFERIORE
    // =========================================================================
    QHBoxLayout *bottomBar = new QHBoxLayout();
    QPushButton *testBtn = new QPushButton("Prova Dialogo", this);
    m_placeInRoomCheck = new QCheckBox("Piazza personaggio nella stanza corrente", this);
    m_placeInRoomCheck->setChecked(true);
    QPushButton *saveBtn = new QPushButton("Salva su Disco (characters.toml)", this);
    saveBtn->setStyleSheet("background-color: #2c4a3e; border-color: #98c379; font-weight: bold; padding: 6px 14px;");

    bottomBar->addWidget(testBtn);
    bottomBar->addSpacing(16);
    bottomBar->addWidget(m_placeInRoomCheck);
    bottomBar->addStretch();
    bottomBar->addWidget(saveBtn);
    mainLayout->addLayout(bottomBar);

   /* setStyleSheet(this->styleSheet() + R"(
        QLabel, QCheckBox { color: #dcdfe4; }
        QTableWidget {
            background-color: #21252b;
            color: #dcdfe4;
            gridline-color: #3e4451;
            border: 1px solid #3e4451;
        }
        QHeaderView::section {
            background-color: #282c34;
            color: #abb2bf;
            padding: 4px;
            border: 1px solid #3e4451;
        }
    )");*/

    // Connessioni
    connect(m_charCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &CharactersEditorDialog::onCharacterChanged);
    connect(newCharBtn, &QPushButton::clicked, this, &CharactersEditorDialog::onNewCharacter);
    connect(delCharBtn, &QPushButton::clicked, this, &CharactersEditorDialog::onDeleteCharacter);
    connect(colorBtn, &QPushButton::clicked, this, &CharactersEditorDialog::onPickColor);

    connect(m_charNameEdit, &QLineEdit::textChanged, this, [this](const QString &txt) {
        if (m_loadingUi) return;
        QString cid = currentCharacterId();
        if (cid.isEmpty()) return;
        QJsonObject cObj = m_charactersData[cid].toObject();
        cObj["name"] = txt.trimmed().isEmpty() ? cid : txt.trimmed();
        m_charactersData[cid] = cObj;
    });

    connect(m_nodesList, &QListWidget::currentRowChanged, this, &CharactersEditorDialog::onNodeSelected);
    connect(addNodeBtn, &QPushButton::clicked, this, &CharactersEditorDialog::onAddStandaloneNode);
    connect(m_delNodeBtn, &QPushButton::clicked, this, &CharactersEditorDialog::onDeleteCurrentNode);

    connect(m_nodeTextEdit, &QTextEdit::textChanged, this, &CharactersEditorDialog::onNodeTextOrFlagChanged);
    connect(m_setFlagEdit, &QLineEdit::textChanged, this, &CharactersEditorDialog::onNodeTextOrFlagChanged);
    connect(addChoiceBtn, &QPushButton::clicked, this, &CharactersEditorDialog::onAddChoiceRow);

    connect(testBtn, &QPushButton::clicked, this, &CharactersEditorDialog::onTestDialogue);
    connect(saveBtn, &QPushButton::clicked, this, &CharactersEditorDialog::onSaveAllToDisk);
}
void CharactersEditorDialog::refreshCharactersCombo(const QString &selectId)
{
    m_charCombo->blockSignals(true);
    m_charCombo->clear();

    int targetIdx = 0;
    for (auto it = m_charactersData.begin(); it != m_charactersData.end(); ++it) {
        QString cid = it.key();
        QString name = it.value().toObject()["name"].toString(cid);
        m_charCombo->addItem(QString("%1 (%2)").arg(name, cid), cid);
        if (cid == selectId) targetIdx = m_charCombo->count() - 1;
    }

    m_charCombo->blockSignals(false);
    if (m_charCombo->count() > 0) {
        m_charCombo->setCurrentIndex(targetIdx);
        onCharacterChanged(targetIdx);
    }
}

void CharactersEditorDialog::onCharacterChanged(int)
{
    QString cid = currentCharacterId();
    if (cid.isEmpty() || !m_charactersData.contains(cid)) return;

    m_loadingUi = true;
    QJsonObject cObj = m_charactersData[cid].toObject();
    m_charNameEdit->setText(cObj["name"].toString(cid));
    m_charColorEdit->setText(cObj["color"].toString("#61afef"));

    QJsonObject nodes = cObj["nodes"].toObject();
    if (nodes.isEmpty() && cid != "detective") {
        QJsonObject startNode;
        startNode["text"] = "Salve, Ispettore.";
        QJsonObject endChoice;
        endChoice["label"] = "Arrivederci.";
        endChoice["next"] = "end";
        startNode["choices"] = QJsonArray{endChoice};
        nodes["start"] = startNode;
        cObj["nodes"] = nodes;
        m_charactersData[cid] = cObj;
    }
    m_loadingUi = false;

    refreshNodesList("start");
}

void CharactersEditorDialog::onNewCharacter()
{
    bool ok = false;
    QString name = QInputDialog::getText(this, "Nuovo Personaggio", "Nome del personaggio (es. Maggiordomo):", QLineEdit::Normal, "", &ok);
    if (!ok || name.trimmed().isEmpty()) return;

    QString cid = slugify(name);
    if (cid.isEmpty()) cid = "pg";
    int n = 2;
    QString base = cid;
    while (m_charactersData.contains(cid)) {
        cid = QString("%1_%2").arg(base).arg(n++);
    }

    QJsonObject startNode;
    startNode["text"] = "Salve, Ispettore.";
    QJsonObject endChoice;
    endChoice["label"] = "Arrivederci.";
    endChoice["next"] = "end";
    startNode["choices"] = QJsonArray{endChoice};

    QJsonObject nodes;
    nodes["start"] = startNode;

    QJsonObject cObj;
    cObj["name"] = name.trimmed();
    cObj["color"] = "#61afef";
    cObj["nodes"] = nodes;

    m_charactersData[cid] = cObj;
    refreshCharactersCombo(cid);
}

void CharactersEditorDialog::onDeleteCharacter()
{
    QString cid = currentCharacterId();
    if (cid.isEmpty()) return;
    if (QMessageBox::question(this, "Conferma", QString("Eliminare '%1'?").arg(cid)) != QMessageBox::Yes) return;

    m_charactersData.remove(cid);
    refreshCharactersCombo();
}

void CharactersEditorDialog::onPickColor()
{
    QColor c = QColorDialog::getColor(QColor(m_charColorEdit->text()), this, "Colore Nome");
    if (!c.isValid()) return;
    m_charColorEdit->setText(c.name());
    QString cid = currentCharacterId();
    if (!cid.isEmpty()) {
        QJsonObject cObj = m_charactersData[cid].toObject();
        cObj["color"] = c.name();
        m_charactersData[cid] = cObj;
    }
}

void CharactersEditorDialog::refreshNodesList(const QString &selectNodeId)
{
    m_nodesList->blockSignals(true);
    m_nodesList->clear();

    QString cid = currentCharacterId();
    QJsonObject nodes = m_charactersData[cid].toObject()["nodes"].toObject();

    QStringList keys = nodes.keys();
    if (keys.removeOne("start")) keys.prepend("start");

    int targetRow = 0;
    for (int i = 0; i < keys.size(); ++i) {
        const QString &nid = keys[i];
        QJsonObject nObj = nodes[nid].toObject();
        QString txt = nObj["text"].toString(nObj["label"].toString()).simplified();
        if (txt.length() > 34) txt = txt.left(34) + "...";

        QListWidgetItem *item = new QListWidgetItem(QString("[%1] %2").arg(nid, txt));
        item->setData(Qt::UserRole, nid);
        m_nodesList->addItem(item);

        if (nid == selectNodeId) targetRow = i;
    }

    m_nodesList->blockSignals(false);
    if (m_nodesList->count() > 0) {
        m_nodesList->setCurrentRow(targetRow);
        loadNodeIntoEditor(keys[targetRow]);
    } else {
        loadNodeIntoEditor(QString());
    }
}

void CharactersEditorDialog::onNodeSelected(int row)
{
    if (row < 0 || row >= m_nodesList->count()) return;
    QString nid = m_nodesList->item(row)->data(Qt::UserRole).toString();
    loadNodeIntoEditor(nid);
}

void CharactersEditorDialog::loadNodeIntoEditor(const QString &nodeId)
{
    m_currentNodeId = nodeId;
    m_loadingUi = true;

    QString cid = currentCharacterId();
    QJsonObject nodes = m_charactersData[cid].toObject()["nodes"].toObject();

    if (nodeId.isEmpty() || !nodes.contains(nodeId)) {
        m_nodeIdEdit->clear();
        m_setFlagEdit->clear();
        m_nodeTextEdit->clear();
        m_choicesTable->setRowCount(0);
        m_delNodeBtn->setEnabled(false);
        m_loadingUi = false;
        return;
    }

    QJsonObject nObj = nodes[nodeId].toObject();
    m_nodeIdEdit->setText(nodeId);
    m_setFlagEdit->setText(nObj["setFlag"].toString());
    m_nodeTextEdit->setPlainText(nObj["text"].toString(nObj["label"].toString()));
    m_delNodeBtn->setEnabled(nodeId != "start");

    m_loadingUi = false;
    rebuildChoicesTable();
}

void CharactersEditorDialog::onNodeTextOrFlagChanged()
{
    if (m_loadingUi || m_currentNodeId.isEmpty()) return;
    QString cid = currentCharacterId();
    if (cid.isEmpty()) return;

    QJsonObject cObj = m_charactersData[cid].toObject();
    QJsonObject nodes = cObj["nodes"].toObject();
    QJsonObject nObj = nodes[m_currentNodeId].toObject();

    nObj["text"] = m_nodeTextEdit->toPlainText().trimmed();
    nObj.remove("label");
    QString flag = m_setFlagEdit->text().trimmed();
    if (flag.isEmpty()) nObj.remove("setFlag");
    else nObj["setFlag"] = flag;

    nodes[m_currentNodeId] = nObj;
    cObj["nodes"] = nodes;
    m_charactersData[cid] = cObj;

    if (QListWidgetItem *item = m_nodesList->currentItem()) {
        QString txt = nObj["text"].toString().simplified();
        if (txt.length() > 34) txt = txt.left(34) + "...";
        item->setText(QString("[%1] %2").arg(m_currentNodeId, txt));
    }
}
void CharactersEditorDialog::rebuildChoicesTable()
{
    m_choicesTable->setRowCount(0);
    QString cid = currentCharacterId();
    QJsonObject nodes = m_charactersData[cid].toObject()["nodes"].toObject();
    QJsonArray choices = nodes[m_currentNodeId].toObject()["choices"].toArray();

    for (int i = 0; i < choices.size(); ++i) {
        QJsonObject c = choices[i].toObject();
        m_choicesTable->insertRow(i);

        QLineEdit *labelEdit = new QLineEdit(c["label"].toString(), m_choicesTable);
        connect(labelEdit, &QLineEdit::textChanged, this, [this]() { syncChoicesFromTable(); });
        m_choicesTable->setCellWidget(i, 0, labelEdit);

        QComboBox *destCombo = new QComboBox(m_choicesTable);
        destCombo->addItem("Chiudi dialogo (end)", "end");
        for (auto it = nodes.begin(); it != nodes.end(); ++it) {
            destCombo->addItem(QString("Vai a [%1]").arg(it.key()), it.key());
        }
        int idx = destCombo->findData(c["next"].toString("end"));
        if (idx >= 0) destCombo->setCurrentIndex(idx);
        connect(destCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { syncChoicesFromTable(); });
        m_choicesTable->setCellWidget(i, 1, destCombo);

        QLineEdit *reqEdit = new QLineEdit(c["requiredFlag"].toString(), m_choicesTable);
        reqEdit->setPlaceholderText("nessuno");
        reqEdit->setMaximumWidth(130);
        connect(reqEdit, &QLineEdit::textChanged, this, [this]() { syncChoicesFromTable(); });
        m_choicesTable->setCellWidget(i, 2, reqEdit);

        QPushButton *branchBtn = new QPushButton("-> Scrivi replica", m_choicesTable);
        connect(branchBtn, &QPushButton::clicked, this, [this, i, labelEdit]() {
            QComboBox *cb = qobject_cast<QComboBox*>(m_choicesTable->cellWidget(i, 1));
            QString curDest = cb ? cb->currentData().toString() : "end";
            if (curDest != "end" && curDest != m_currentNodeId) {
                refreshNodesList(curDest);
                return;
            }
            QString newId = uniqueNodeId(labelEdit->text());
            QString cid = currentCharacterId();
            QJsonObject cObj = m_charactersData[cid].toObject();
            QJsonObject nodes = cObj["nodes"].toObject();

            QJsonObject newNode;
            newNode["text"] = "Scrivi qui la replica del personaggio...";
            QJsonObject backChoice;
            backChoice["label"] = "Un'altra domanda...";
            backChoice["next"] = "start";
            QJsonObject endChoice;
            endChoice["label"] = "Arrivederci.";
            endChoice["next"] = "end";
            newNode["choices"] = QJsonArray{backChoice, endChoice};
            nodes[newId] = newNode;

            QJsonObject curNode = nodes[m_currentNodeId].toObject();
            QJsonArray curChoices = curNode["choices"].toArray();
            QJsonObject ch = curChoices[i].toObject();
            ch["next"] = newId;
            curChoices[i] = ch;
            curNode["choices"] = curChoices;
            nodes[m_currentNodeId] = curNode;

            cObj["nodes"] = nodes;
            m_charactersData[cid] = cObj;
            refreshNodesList(newId);
            m_nodeTextEdit->setFocus();
            m_nodeTextEdit->selectAll();
        });
        m_choicesTable->setCellWidget(i, 3, branchBtn);

        QPushButton *delBtn = new QPushButton("X", m_choicesTable);
        delBtn->setStyleSheet("color: #e06c75; font-weight: bold;");
        delBtn->setMaximumWidth(32);
        connect(delBtn, &QPushButton::clicked, this, [this, i]() {
            m_choicesTable->removeRow(i);
            syncChoicesFromTable();
            rebuildChoicesTable();
        });
        m_choicesTable->setCellWidget(i, 4, delBtn);
    }
}

void CharactersEditorDialog::syncChoicesFromTable()
{
    if (m_currentNodeId.isEmpty()) return;
    QString cid = currentCharacterId();
    QJsonObject cObj = m_charactersData[cid].toObject();
    QJsonObject nodes = cObj["nodes"].toObject();
    QJsonObject nObj = nodes[m_currentNodeId].toObject();

    QJsonArray newChoices;
    for (int r = 0; r < m_choicesTable->rowCount(); ++r) {
        auto *lbl = qobject_cast<QLineEdit*>(m_choicesTable->cellWidget(r, 0));
        auto *dst = qobject_cast<QComboBox*>(m_choicesTable->cellWidget(r, 1));
        auto *req = qobject_cast<QLineEdit*>(m_choicesTable->cellWidget(r, 2));
        if (!lbl || !dst || !req) continue;

        QJsonObject ch;
        ch["label"] = lbl->text().trimmed();
        ch["next"] = dst->currentData().toString();
        if (!req->text().trimmed().isEmpty()) {
            ch["requiredFlag"] = req->text().trimmed();
        }
        newChoices.append(ch);
    }

    nObj["choices"] = newChoices;
    nodes[m_currentNodeId] = nObj;
    cObj["nodes"] = nodes;
    m_charactersData[cid] = cObj;
}

void CharactersEditorDialog::onAddChoiceRow()
{
    if (m_currentNodeId.isEmpty()) return;
    QString cid = currentCharacterId();
    QJsonObject cObj = m_charactersData[cid].toObject();
    QJsonObject nodes = cObj["nodes"].toObject();
    QJsonObject nObj = nodes[m_currentNodeId].toObject();

    QJsonArray choices = nObj["choices"].toArray();
    QJsonObject ch;
    ch["label"] = "Nuova domanda...";
    ch["next"] = "end";
    choices.append(ch);

    nObj["choices"] = choices;
    nodes[m_currentNodeId] = nObj;
    cObj["nodes"] = nodes;
    m_charactersData[cid] = cObj;

    rebuildChoicesTable();
}

void CharactersEditorDialog::onAddStandaloneNode()
{
    bool ok = false;
    QString hint = QInputDialog::getText(this, "Nuova Battuta", "Etichetta breve (es. 'alibi'):", QLineEdit::Normal, "", &ok);
    if (!ok || hint.trimmed().isEmpty()) return;

    QString newId = uniqueNodeId(hint);
    QString cid = currentCharacterId();
    QJsonObject cObj = m_charactersData[cid].toObject();
    QJsonObject nodes = cObj["nodes"].toObject();

    QJsonObject newNode;
    newNode["text"] = "Scrivi qui...";
    QJsonObject endCh;
    endCh["label"] = "Arrivederci.";
    endCh["next"] = "end";
    newNode["choices"] = QJsonArray{endCh};

    nodes[newId] = newNode;
    cObj["nodes"] = nodes;
    m_charactersData[cid] = cObj;

    refreshNodesList(newId);
}

void CharactersEditorDialog::onDeleteCurrentNode()
{
    if (m_currentNodeId.isEmpty() || m_currentNodeId == "start") return;
    QString cid = currentCharacterId();
    QJsonObject cObj = m_charactersData[cid].toObject();
    QJsonObject nodes = cObj["nodes"].toObject();
    nodes.remove(m_currentNodeId);
    cObj["nodes"] = nodes;
    m_charactersData[cid] = cObj;
    refreshNodesList("start");
}

void CharactersEditorDialog::onTestDialogue()
{
    QString cid = currentCharacterId();
    QJsonObject cObj = m_charactersData[cid].toObject();
    QJsonObject nodes = cObj["nodes"].toObject();
    if (!nodes.contains("start")) return;

    QDialog dlg(this);
    dlg.setWindowTitle("Prova Dialogo: " + cObj["name"].toString(cid));
    dlg.setStyleSheet(this->styleSheet());
    dlg.resize(480, 340);

    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    QLabel *speech = new QLabel(&dlg);
    speech->setWordWrap(true);
    speech->setStyleSheet("padding: 12px; background-color: #1e222a; border-radius: 6px; font-size: 14px;");
    lay->addWidget(speech);

    QVBoxLayout *btnsLay = new QVBoxLayout();
    lay->addLayout(btnsLay);
    lay->addStretch();

    auto showNode = [&](auto &self, const QString &nid) -> void {
        while (QLayoutItem *it = btnsLay->takeAt(0)) {
            if (it->widget()) it->widget()->deleteLater();
            delete it;
        }
        if (nid == "end" || !nodes.contains(nid)) {
            speech->setText("[Fine conversazione]");
            QPushButton *again = new QPushButton("Ricomincia", &dlg);
            connect(again, &QPushButton::clicked, [&]() { self(self, "start"); });
            btnsLay->addWidget(again);
            return;
        }
        QJsonObject n = nodes[nid].toObject();
        speech->setText(cObj["name"].toString(cid) + ":\n\n" + n["text"].toString());
        QJsonArray choices = n["choices"].toArray();
        for (const QJsonValue &v : choices) {
            QJsonObject ch = v.toObject();
            QPushButton *b = new QPushButton(ch["label"].toString(), &dlg);
            b->setStyleSheet("text-align: left; padding: 6px;");
            QString next = ch["next"].toString("end");
            connect(b, &QPushButton::clicked, [&, next]() { self(self, next); });
            btnsLay->addWidget(b);
        }
    };
    showNode(showNode, "start");
    dlg.exec();
}

void CharactersEditorDialog::onSaveAllToDisk()
{
    if (m_loader.saveCharactersToDisk(m_charactersData)) {
        m_activeCharId = currentCharacterId();
        m_placeInRoom = m_placeInRoomCheck->isChecked();
        accept();
    } else {
        QMessageBox::warning(this, "Errore", "Errore salvataggio characters.toml");
    }
}

QString CharactersEditorDialog::slugify(const QString &text) const
{
    QString s = text.trimmed().toLower();
    s.replace(QRegularExpression("[^a-z0-9]+"), "_");
    s.remove(QRegularExpression("^_+|_+$"));
    return s;
}

QString CharactersEditorDialog::uniqueNodeId(const QString &hint) const
{
    QString base = slugify(hint);
    if (base.isEmpty()) base = "battuta";
    if (base.length() > 24) base = base.left(24);
    QJsonObject nodes = m_charactersData[currentCharacterId()].toObject()["nodes"].toObject();
    if (!nodes.contains(base) && base != "end") return base;
    int c = 2;
    while (nodes.contains(QString("%1_%2").arg(base).arg(c))) ++c;
    return QString("%1_%2").arg(base).arg(c);
}

QString CharactersEditorDialog::currentCharacterId() const
{
    return m_charCombo ? m_charCombo->currentData().toString() : QString();
}

