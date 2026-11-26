#include "backend.h"
#include "bootrecord.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("claudeboot"));
    app.setApplicationVersion(QStringLiteral(CLAUDEBOOT_VERSION));
    app.setDesktopFileName(QStringLiteral("claudeboot"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("claudeboot")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("claudeboot - boot time viewer"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption history(QStringLiteral("history"), QStringLiteral("History file."),
                               QStringLiteral("path"),
                               QString::fromLatin1(boot::DefaultHistoryPath));
    QCommandLineOption shot(QStringLiteral("screenshot"),
                            QStringLiteral("Save the window to an image and exit."),
                            QStringLiteral("file"));
    QCommandLineOption page(QStringLiteral("page"),
                            QStringLiteral("Page to open: boot or system."),
                            QStringLiteral("name"), QStringLiteral("boot"));
    parser.addOptions({history, shot, page});
    parser.process(app);

    Backend backend(parser.value(history));

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        {QStringLiteral("backend"), QVariant::fromValue(&backend)},
        {QStringLiteral("startPage"), parser.value(page) == QLatin1String("system") ? 1 : 0},
        {QStringLiteral("releaseText"),
         QStringLiteral("v%1  ·  %2").arg(QStringLiteral(CLAUDEBOOT_VERSION),
                                          QStringLiteral(CLAUDEBOOT_DATE))},
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("ClaudeBoot", "Main");

    if (parser.isSet(shot)) {
        QTimer::singleShot(1500, &app, [&] {
            auto *window = engine.rootObjects().isEmpty()
                               ? nullptr
                               : qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
            const bool saved = window && window->grabWindow().save(parser.value(shot));
            QCoreApplication::exit(saved ? 0 : 1);
        });
    }
    return app.exec();
}
