#include "storyloader.h"
#include <QCoreApplication>
#include <QFile>
#include <QTextStream>
#include <QJsonDocument>
#include <QDirIterator>
#include <QDebug>
#include <sstream>
#include <toml++/toml.hpp>
#include <QSettings>


StoryLoader::StoryLoader(const QString &storyFolderName)
    : m_storyFolderName(storyFolderName)
{
    m_storyDir = QDir(":/stories/" + storyFolderName);
}
QString StoryLoader::storiesRootPath()
{
    QSettings settings("MisteryEngine", "EditorConfig");
    QString savedPath = settings.value("storiesRootPath").toString();
    if (!savedPath.isEmpty() && QDir(savedPath).exists()) {
        return savedPath;
    }

    QDir appDir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 5; ++i) {
        if (appDir.exists("stories")) {
            return appDir.filePath("stories");
        }
        if (!appDir.cdUp()) break;
    }

    QDir curDir(QDir::currentPath());
    for (int i = 0; i < 5; ++i) {
        if (curDir.exists("stories")) {
            return curDir.filePath("stories");
        }
        if (!curDir.cdUp()) break;
    }

    QString fallback = QDir::homePath() + "/MisteryEngine_Stories";
    QDir().mkpath(fallback);
    return fallback;
}

void StoryLoader::setCustomStoriesRootPath(const QString &path)
{
    if (!path.isEmpty() && QDir(path).exists()) {
        QSettings settings("MisteryEngine", "EditorConfig");
        settings.setValue("storiesRootPath", path);
    }
}

QString StoryLoader::sourceStoryPath() const
{
    return storiesRootPath() + "/" + m_storyFolderName;
}



QJsonObject StoryLoader::loadManifest() const
{
    QString diskPath = sourceStoryPath() + "/manifest.toml";
    if (QFile::exists(diskPath)) return readTomlFile(diskPath);
    return readTomlFile(m_storyDir.filePath("manifest.toml"));
}

QJsonObject StoryLoader::loadRoom(const QString &roomId) const
{
    QString diskPath = sourceStoryPath() + "/rooms/" + roomId + ".toml";
    if (QFile::exists(diskPath)) return readTomlFile(diskPath);
    return readTomlFile(m_storyDir.filePath("rooms/" + roomId + ".toml"));
}

QJsonObject StoryLoader::loadCharacters() const
{
    QString diskPath = sourceStoryPath() + "/characters.toml";
    if (QFile::exists(diskPath)) return readTomlFile(diskPath);
    return readTomlFile(m_storyDir.filePath("characters.toml"));
}

QJsonObject StoryLoader::loadItems() const
{
    QString diskPath = sourceStoryPath() + "/items.toml";
    if (QFile::exists(diskPath)) return readTomlFile(diskPath);
    return readTomlFile(m_storyDir.filePath("items.toml"));
}

QString StoryLoader::assetPath(const QString &relativePath) const
{
    QString diskPath = sourceStoryPath() + "/" + relativePath;
    if (QFile::exists(diskPath)) return diskPath;
    return m_storyDir.filePath(relativePath);
}

bool StoryLoader::saveRoomToDisk(const QString &roomId, const QJsonArray &hotspots, const QJsonArray &texts) const
{
    QString filePath = sourceStoryPath() + "/rooms/" + roomId + ".toml";
    QJsonObject currentRoom = loadRoom(roomId);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Impossibile scrivere sul file:" << filePath;
        return false;
    }

    QTextStream out(&file);
    out << "id = \"" << currentRoom["id"].toString(roomId) << "\"\n";
    out << "title = \"" << currentRoom["title"].toString(roomId) << "\"\n";
    if (currentRoom.contains("background")) {
        out << "background = \"" << currentRoom["background"].toString() << "\"\n";
    }
    if (currentRoom.contains("backgroundColor")) {
        out << "backgroundColor = \"" << currentRoom["backgroundColor"].toString() << "\"\n";
    }
    if (currentRoom.contains("music")) {
        out << "music = \"" << currentRoom["music"].toString() << "\"\n";
    }

    // Preserva playerStart se presente
    if (currentRoom.contains("playerStart")) {
        QJsonArray ps = currentRoom["playerStart"].toArray();
        if (ps.size() >= 2) {
            out << "playerStart = [" << ps[0].toInt() << ", " << ps[1].toInt() << "]\n";
        }
    }

    // Preserva walkbox se presente
    if (currentRoom.contains("walkbox")) {
        QJsonArray wb = currentRoom["walkbox"].toArray();
        if (!wb.isEmpty()) {
            QStringList pts;
            for (const QJsonValue &ptVal : wb) {
                QJsonArray pt = ptVal.toArray();
                if (pt.size() >= 2) {
                    pts << QString("[%1, %2]").arg(pt[0].toInt()).arg(pt[1].toInt());
                }
            }
            out << "walkbox = [" << pts.join(", ") << "]\n";
        }
    }
    out << "\n";

    // Preserva la configurazione [player] se presente
    if (currentRoom.contains("player")) {
        QJsonObject pObj = currentRoom["player"].toObject();
        out << "[player]\n";
        if (pObj.contains("spriteSheet")) out << "spriteSheet = \"" << pObj["spriteSheet"].toString() << "\"\n";
        if (pObj.contains("frameCount"))  out << "frameCount = " << pObj["frameCount"].toInt(1) << "\n";
        if (pObj.contains("frameMs"))     out << "frameMs = " << pObj["frameMs"].toInt(100) << "\n";
        if (pObj.contains("moveSpeed"))   out << "moveSpeed = " << pObj["moveSpeed"].toDouble(320.0) << "\n";
        out << "\n";
    }

    // 1. Salva tutti gli hotspot
    for (const QJsonValue &val : hotspots) {
        QJsonObject obj = val.toObject();
        out << "[[hotspots]]\n";
        for (auto it = obj.begin(); it != obj.end(); ++it) {
            QString key = it.key();
            QJsonValue v = it.value();
            if (v.isBool()) {
                out << key << " = " << (v.toBool() ? "true" : "false") << "\n";
            } else if (v.isDouble()) {
                out << key << " = " << v.toInt() << "\n";
            } else if (v.isString()) {
                QString escaped = v.toString().replace("\"", "\\\"");
                out << key << " = \"" << escaped << "\"\n";
            } else if (v.isArray()) {
                QStringList items;
                for (const QJsonValue &arrVal : v.toArray()) {
                    if (arrVal.isDouble()) {
                        items << QString::number(arrVal.toInt());
                    } else {
                        items << "\"" + arrVal.toString() + "\"";
                    }
                }
                out << key << " = [" << items.join(", ") << "]\n";
            }
        }
        out << "\n";
    }

    // 2. Salva tutti i riquadri di testo nella scena
    for (const QJsonValue &val : texts) {
        QJsonObject obj = val.toObject();
        out << "[[texts]]\n";
        for (auto it = obj.begin(); it != obj.end(); ++it) {
            QString key = it.key();
            QJsonValue v = it.value();
            if (v.isBool()) {
                out << key << " = " << (v.toBool() ? "true" : "false") << "\n";
            } else if (v.isDouble()) {
                out << key << " = " << v.toInt() << "\n";
            } else if (v.isString()) {
                QString escaped = v.toString().replace("\"", "\\\"").replace("\n", "\\n");
                out << key << " = \"" << escaped << "\"\n";
            }
        }
        out << "\n";
    }

    return true;
}

bool StoryLoader::saveItemsToDisk(const QJsonObject &itemsData) const
{
    QString filePath = sourceStoryPath() + "/items.toml";
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Impossibile scrivere su items.toml:" << filePath;
        return false;
    }

    QTextStream out(&file);
    out << "# Catalogo oggetti e combinazioni\n\n";

    // 1. Scrive tutti gli oggetti singoli
    for (auto it = itemsData.begin(); it != itemsData.end(); ++it) {
        if (it.key() == "combinations") continue;
        QJsonObject obj = it.value().toObject();
        out << "[" << it.key() << "]\n";
        for (auto prop = obj.begin(); prop != obj.end(); ++prop) {
            QString escaped = prop.value().toString().replace("\"", "\\\"").replace("\n", "\\n");
            out << prop.key() << " = \"" << escaped << "\"\n";
        }
        out << "\n";
    }

    // 2. Scrive tutte le combinazioni
    QJsonObject combos = itemsData["combinations"].toObject();
    for (auto it = combos.begin(); it != combos.end(); ++it) {
        QJsonObject cObj = it.value().toObject();
        out << "[combinations.\"" << it.key() << "\"]\n";
        out << "result = \"" << cObj["result"].toString() << "\"\n";
        out << "consume = " << (cObj["consume"].toBool(true) ? "true" : "false") << "\n";
        QString escapedMsg = cObj["message"].toString().replace("\"", "\\\"").replace("\n", "\\n");
        out << "message = \"" << escapedMsg << "\"\n\n";
    }

    return true;
}

bool StoryLoader::saveCharactersToDisk(const QJsonObject &charactersData) const
{
    QString filePath = sourceStoryPath() + "/characters.toml";
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Impossibile scrivere su characters.toml:" << filePath;
        return false;
    }

    QTextStream out(&file);
    out << "# Personaggi e alberi di dialogo\n\n";

    for (auto charIt = charactersData.begin(); charIt != charactersData.end(); ++charIt) {
        QString charId = charIt.key();
        QJsonObject charObj = charIt.value().toObject();

        out << "[" << charId << "]\n";
        out << "name = \"" << charObj["name"].toString(charId).replace("\"", "\\\"") << "\"\n";
        out << "color = \"" << charObj["color"].toString("#ffffff") << "\"\n\n";

        QJsonObject nodes = charObj["nodes"].toObject();
        for (auto nodeIt = nodes.begin(); nodeIt != nodes.end(); ++nodeIt) {
            QString nodeId = nodeIt.key();
            QJsonObject nodeObj = nodeIt.value().toObject();

            out << "[" << charId << ".nodes." << nodeId << "]\n";
            QString escapedText = nodeObj["text"].toString().replace("\"", "\\\"").replace("\n", "\\n");
            out << "text = \"" << escapedText << "\"\n";

            if (nodeObj.contains("setFlag") && !nodeObj["setFlag"].toString().isEmpty()) {
                out << "setFlag = \"" << nodeObj["setFlag"].toString() << "\"\n";
            }
            out << "\n";

            QJsonArray choices = nodeObj["choices"].toArray();
            for (const QJsonValue &cVal : choices) {
                QJsonObject cObj = cVal.toObject();
                out << "[[" << charId << ".nodes." << nodeId << ".choices]]\n";
                QString escapedLabel = cObj["label"].toString().replace("\"", "\\\"");
                out << "label = \"" << escapedLabel << "\"\n";
                out << "next = \"" << cObj["next"].toString("end") << "\"\n";
                if (cObj.contains("requiredFlag") && !cObj["requiredFlag"].toString().isEmpty()) {
                    out << "requiredFlag = \"" << cObj["requiredFlag"].toString() << "\"\n";
                }
                out << "\n";
            }
        }
    }

    return true;
}

bool StoryLoader::createOrUpdateRoomMetadata(const QString &roomId, const QString &title, const QString &bgPath, const QString &bgColor, bool isNewRoom) const
{
    QString filePath = sourceStoryPath() + "/rooms/" + roomId + ".toml";
    QFileInfo fi(filePath);
    QDir().mkpath(fi.absolutePath()); // Crea eventuali sottocartelle (es. rooms/paese1/)

    QJsonArray existingHotspots;
    QJsonArray existingTexts;
    QString existingMusic;

    if (!isNewRoom && QFile::exists(filePath)) {
        QJsonObject oldRoom = loadRoom(roomId);
        existingHotspots = oldRoom["hotspots"].toArray();
        existingTexts = oldRoom["texts"].toArray();
        existingMusic = oldRoom["music"].toString();
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Impossibile scrivere la stanza:" << filePath;
        return false;
    }

    QTextStream out(&file);
    out << "id = \"" << roomId << "\"\n";
    out << "title = \"" << title.trimmed().replace("\"", "\\\"") << "\"\n";
    if (!bgPath.trimmed().isEmpty()) {
        out << "background = \"" << bgPath.trimmed() << "\"\n";
    }
    if (!bgColor.trimmed().isEmpty()) {
        out << "backgroundColor = \"" << bgColor.trimmed() << "\"\n";
    }
    if (!existingMusic.isEmpty()) {
        out << "music = \"" << existingMusic << "\"\n";
    }
    out << "\n";

    if (!isNewRoom) {
        return saveRoomToDisk(roomId, existingHotspots, existingTexts);
    }
    return true;
}




QJsonObject StoryLoader::readTomlFile(const QString &filePath) const
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Impossibile aprire il file TOML:" << filePath;
        return QJsonObject();
    }

    QByteArray rawData = file.readAll();
    try {
        toml::table tbl = toml::parse(std::string_view(rawData.constData(), rawData.size()));
        std::ostringstream oss;
        oss << toml::json_formatter{ tbl };
        QJsonDocument doc = QJsonDocument::fromJson(QByteArray::fromStdString(oss.str()));
        return doc.object();
    } catch (const toml::parse_error &err) {
        qWarning() << "Errore TOML in" << filePath << ":" << err.description().data();
        return QJsonObject();
    }
}
bool StoryLoader::exportStandaloneQrc(const QString &outputQrcFilePath) const
{
    QString storyRoot = sourceStoryPath();
    QDir rootDir(storyRoot);
    if (!rootDir.exists()) {
        qWarning() << "Cartella storia non trovata:" << storyRoot;
        return false;
    }

    QFile qrcFile(outputQrcFilePath);
    if (!qrcFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Impossibile scrivere il file .qrc:" << outputQrcFilePath;
        return false;
    }

    QFileInfo qrcInfo(outputQrcFilePath);
    QDir qrcDir = qrcInfo.absoluteDir();

    QTextStream out(&qrcFile);
    out << "<RCC>\n";
    out << "    <qresource prefix=\"/stories/" << m_storyFolderName << "\">\n";

    QDirIterator it(storyRoot, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QString fullFilePath = it.next();
        QString aliasPath = rootDir.relativeFilePath(fullFilePath);
        QString relToQrc = qrcDir.relativeFilePath(fullFilePath);
        out << "        <file alias=\"" << aliasPath << "\">" << relToQrc << "</file>\n";
    }

    out << "    </qresource>\n";
    out << "</RCC>\n";
    return true;
}

