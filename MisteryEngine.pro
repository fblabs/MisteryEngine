CONFIG += debug

QT += core gui widgets multimedia

CONFIG += c++17

INCLUDEPATH += $$PWD

# File sempre compilati (sia Editor che Gioco Standalone)
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    playeritem.cpp \
    storyloader.cpp \
    gamestate.cpp \
    hotspotitem.cpp \
    walkboxhelper.cpp

HEADERS += \
    mainwindow.h \
    playeritem.h \
    storyloader.h \
    gamestate.h \
    hotspotitem.h \
    walkboxhelper.h

FORMS += \
    mainwindow.ui

# Compilazione condizionale:
# - Senza parametri (da Qt Creator): STANDALONE_STORY e' vuota -> compila con l'Editor
# - Da terminale con STANDALONE_STORY=nome_storia -> compila solo il Gioco Standalone
isEmpty(STANDALONE_STORY) {
    DEFINES += MISTERY_EDITOR
    INCLUDEPATH += $$PWD/editor $$PWD/editor/dialogs

    SOURCES += \
        editor/dialogs/characterseditordialog.cpp \
        editor/dialogs/hotspotpropertiesdialog.cpp \
        editor/dialogs/itemscatalogdialog.cpp \
        editor/dialogs/worldmapdialog.cpp \
        editor/editorsidebar.cpp \
        editor/walkboxeditor.cpp

    HEADERS += \
        editor/dialogs/characterseditordialog.h \
        editor/dialogs/hotspotpropertiesdialog.h \
        editor/dialogs/itemscatalogdialog.h \
        editor/dialogs/worldmapdialog.h \
        editor/editorsidebar.h \
        editor/walkboxeditor.h
} else {
    DEFINES += MISTERY_STANDALONE_STORY=\\\"$$STANDALONE_STORY\\\"
    RESOURCES += $$PWD/standalone_$${STANDALONE_STORY}.qrc
}

# Cartella di output:
# - Sviluppo (Qt Creator): cartella fissa (Editor_dev) per evitare errori al cambio di data
# - Release (con RELEASE_BUILD=1): cartella datata (es. Editor_2027-01-02 o Standalone_storia_2027-01-02)
BUILD_DATE = $$system(date +%Y-%m-%d)

isEmpty(STANDALONE_STORY) {
    TARGET = MisteryEngine_Editor
    isEmpty(RELEASE_BUILD) {
        DESTDIR = $$PWD/releases/Editor_dev
    } else {
        DESTDIR = $$PWD/releases/Editor_$${BUILD_DATE}
    }
} else {
    TARGET = $$STANDALONE_STORY
    isEmpty(RELEASE_BUILD) {
        DESTDIR = $$PWD/releases/Standalone_$${STANDALONE_STORY}_dev
    } else {
        DESTDIR = $$PWD/releases/Standalone_$${STANDALONE_STORY}_$${BUILD_DATE}
    }
}

APP_VERSION = "1.1.002"
DEFINES += APP_VERSION_STR=\\\"$$APP_VERSION\\\"
