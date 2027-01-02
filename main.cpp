#include "mainwindow.h"
#include "storyloader.h"
#include <QApplication>
#include <QSplashScreen>
#include <QPainter>
#include <QPixmap>
#include <QRadialGradient>
#include <QTimer>
#include <QFont>
#include <QFile>
#include <QKeyEvent>
#include <QMouseEvent>
#include <functional>

#ifndef APP_VERSION_STR
#define APP_VERSION_STR "1.1.002"
#endif

class InteractiveSplashScreen : public QSplashScreen {
public:
    explicit InteractiveSplashScreen(const QPixmap &pixmap)
        : QSplashScreen(pixmap) {}

    std::function<void()> onDismissed;

protected:
    void mousePressEvent(QMouseEvent *event) override {
        event->accept();
        if (onDismissed) onDismissed();
    }

    void keyPressEvent(QKeyEvent *event) override {
        if (event->key() == Qt::Key_Return ||
            event->key() == Qt::Key_Enter ||
            event->key() == Qt::Key_Space ||
            event->key() == Qt::Key_Escape) {
            event->accept();
            if (onDismissed) onDismissed();
            return;
        }
        QSplashScreen::keyPressEvent(event);
    }
};

static QPixmap loadCustomSplash()
{
    QStringList candidates;

#ifdef MISTERY_STANDALONE_STORY
    QString storyId = QStringLiteral(MISTERY_STANDALONE_STORY);
    candidates << QString(":/stories/%1/assets/splash.png").arg(storyId)
               << QString("%1/%2/assets/splash.png").arg(StoryLoader::storiesRootPath(), storyId);
#endif

    candidates << ":/assets/splash.png"
               << QCoreApplication::applicationDirPath() + "/assets/splash.png"
               << QCoreApplication::applicationDirPath() + "/../../assets/splash.png";

    for (const QString &path : candidates) {
        if (QFile::exists(path)) {
            QPixmap img(path);
            if (!img.isNull()) {
                return img.scaled(800, 450, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            }
        }
    }
    return QPixmap();
}

static QPixmap createEngineSplashPixmap()
{
    QPixmap base = loadCustomSplash();

    if (base.isNull()) {
        base = QPixmap(800, 450);
        QPainter p(&base);
        p.setRenderHint(QPainter::Antialiasing);

        QRadialGradient bgGrad(400, 200, 460);
        bgGrad.setColorAt(0.0, QColor("#2a2f3a"));
        bgGrad.setColorAt(1.0, QColor("#13151a"));
        p.fillRect(base.rect(), bgGrad);

        p.setPen(QPen(QColor(255, 255, 255, 14), 1));
        for (int x = 40; x < 800; x += 40) p.drawLine(x, 0, x, 450);
        for (int y = 40; y < 450; y += 40) p.drawLine(0, y, 800, y);

        p.setPen(QPen(QColor(229, 192, 123, 55), 8));
        p.setBrush(QColor(97, 175, 239, 18));
        p.drawEllipse(QPointF(400, 175), 95, 95);
        p.setPen(QPen(QColor(229, 192, 123, 75), 12, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(468, 243), QPointF(535, 310));

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor("#e5c07b"), 2));
        p.drawRoundedRect(base.rect().adjusted(10, 10, -10, -10), 10, 10);

        p.setPen(QColor("#e5c07b"));
        p.setFont(QFont("Noto Sans", 34, QFont::Bold));
#ifdef MISTERY_STANDALONE_STORY
        p.drawText(QRect(40, 125, 720, 60), Qt::AlignCenter, QStringLiteral(MISTERY_STANDALONE_STORY).replace("_", " ").toUpper());
#else
        p.drawText(QRect(40, 125, 720, 60), Qt::AlignCenter, "MISTERY ENGINE");
#endif

        p.setPen(QColor("#d0d7de"));
        p.setFont(QFont("Noto Sans", 13));
#ifdef MISTERY_STANDALONE_STORY
        p.drawText(QRect(40, 190, 720, 32), Qt::AlignCenter, "Powered by MisteryEngine");
#else
        p.drawText(QRect(40, 190, 720, 32), Qt::AlignCenter, "2.5D Adventure & Detective Game Studio");
#endif
    }

    QPainter p(&base);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(QRect(0, base.height() - 44, base.width(), 44), QColor(14, 16, 20, 200));

    p.setFont(QFont("Noto Sans", 11, QFont::Bold));
    p.setPen(QColor("#98c379"));
    p.drawText(base.rect().adjusted(24, 0, -24, -12), Qt::AlignBottom | Qt::AlignRight,
               QString("Build v %1").arg(QStringLiteral(APP_VERSION_STR)));

    return base;
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    InteractiveSplashScreen splash(createEngineSplashPixmap());
    splash.setWindowFlags(Qt::SplashScreen | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    splash.show();
    splash.activateWindow();
    splash.setFocus();
    splash.showMessage("Clic o Invio per iniziare...", Qt::AlignBottom | Qt::AlignLeft, QColor("#e6e6e6"));
    a.processEvents();

    MainWindow w;
    bool mainShown = false;

    auto launchMain = [&]() {
        if (mainShown) return;
        mainShown = true;
#ifdef MISTERY_STANDALONE_STORY
        w.showFullScreen();
#else
        w.showMaximized();
#endif
        splash.finish(&w);
    };

    splash.onDismissed = launchMain;
    QTimer::singleShot(3200, launchMain);

    return a.exec();
}
