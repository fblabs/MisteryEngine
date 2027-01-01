#ifndef CHARACTERSEDITORDIALOG_H
#define CHARACTERSEDITORDIALOG_H

#include <QDialog>
#include <QJsonObject>
#include <QString>
#include "storyloader.h"

class QComboBox;
class QLineEdit;
class QTextEdit;
class QListWidget;
class QTableWidget;
class QCheckBox;
class QPushButton;

class CharactersEditorDialog : public QDialog {
    Q_OBJECT
public:
    explicit CharactersEditorDialog(const QJsonObject &charactersData,
                                    const StoryLoader &loader,
                                    QWidget *parent = nullptr);

    QJsonObject charactersData() const { return m_charactersData; }
    bool shouldPlaceInRoom() const { return m_placeInRoom; }
    QString activeCharacterId() const { return m_activeCharId; }

private slots:
    void onCharacterChanged(int index);
    void onNewCharacter();
    void onDeleteCharacter();
    void onPickColor();

    void onNodeSelected(int row);
    void onAddStandaloneNode();
    void onDeleteCurrentNode();

    void onNodeTextOrFlagChanged();
    void onAddChoiceRow();
    void onTestDialogue();
    void onSaveAllToDisk();

private:
    void setupUi();
    void refreshCharactersCombo(const QString &selectId = QString());
    void refreshNodesList(const QString &selectNodeId = QString());
    void loadNodeIntoEditor(const QString &nodeId);
    void rebuildChoicesTable();
    void syncChoicesFromTable();

    QString slugify(const QString &text) const;
    QString uniqueNodeId(const QString &hint) const;
    QString currentCharacterId() const;

    QJsonObject m_charactersData;
    const StoryLoader &m_loader;
    bool m_placeInRoom = false;
    QString m_activeCharId;
    QString m_currentNodeId;
    bool m_loadingUi = false;

    // Barra Personaggio
    QComboBox *m_charCombo = nullptr;
    QLineEdit *m_charNameEdit = nullptr;
    QLineEdit *m_charColorEdit = nullptr;
    QCheckBox *m_placeInRoomCheck = nullptr;

    // Sinistra: Elenco Battute
    QListWidget *m_nodesList = nullptr;

    // Destra: Scheda Battuta + Tabella Risposte Inline
    QLineEdit *m_nodeIdEdit = nullptr;
    QLineEdit *m_setFlagEdit = nullptr;
    QTextEdit *m_nodeTextEdit = nullptr;
    QPushButton *m_delNodeBtn = nullptr;
    QTableWidget *m_choicesTable = nullptr;
};

#endif // CHARACTERSEDITORDIALOG_H
