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
        editor/editorsidebar.cpp

    HEADERS += \
        editor/dialogs/characterseditordialog.h \
        editor/dialogs/hotspotpropertiesdialog.h \
        editor/dialogs/itemscatalogdialog.h \
        editor/editorsidebar.h
} else {
    TARGET = $$STANDALONE_STORY
    DEFINES += MISTERY_STANDALONE_STORY=\\\"$$STANDALONE_STORY\\\"
    RESOURCES += $$PWD/standalone_$${STANDALONE_STORY}.qrc
}

# Cartella di output ordinata con Modalita e Data (es. releases/Editor_2027-01-01/ o releases/Standalone_riprova_2027-01-01/)
BUILD_DATE = $$system(date +%Y-%m-%d)

isEmpty(STANDALONE_STORY) {
    TARGET = MisteryEngine_Editor
    DESTDIR = $$PWD/releases/Editor_$${BUILD_DATE}
} else {
    TARGET = $$STANDALONE_STORY
    DESTDIR = $$PWD/releases/Standalone_$${STANDALONE_STORY}_$${BUILD_DATE}
}



