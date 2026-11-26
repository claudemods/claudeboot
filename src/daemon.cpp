// claudebootd: waits for startup to finish, records this boot, exits.
#include "bootrecord.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QThread>
#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("claudebootd"));
    app.setApplicationVersion(QStringLiteral(CLAUDEBOOT_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("claudeboot boot time recorder"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption output(QStringLiteral("output"), QStringLiteral("History file."),
                              QStringLiteral("path"),
                              QString::fromLatin1(boot::DefaultHistoryPath));
    QCommandLineOption timeout(QStringLiteral("timeout"),
                               QStringLiteral("Seconds to wait for startup to finish."),
                               QStringLiteral("seconds"), QStringLiteral("900"));
    parser.addOptions({output, timeout});
    parser.process(app);

    const qint64 limitMs = parser.value(timeout).toLongLong() * 1000;
    QElapsedTimer clock;
    clock.start();

    for (;;) {
        bool finished = false;
        QString error;
        if (const auto record = boot::readCurrent(&finished, &error)) {
            if (!boot::appendHistory(parser.value(output), *record, &error)) {
                std::fprintf(stderr, "%s\n", qPrintable(error));
                return 1;
            }
            std::printf("Recorded boot %s: BIOS %.1f s, total %.1f s\n",
                        qPrintable(record->bootId), record->biosSec, record->totalSec);
            return 0;
        }
        if (clock.elapsed() >= limitMs) {
            std::fprintf(stderr, "Gave up: %s\n",
                         error.isEmpty() ? "startup has not finished" : qPrintable(error));
            return 1;
        }
        QThread::sleep(2);
    }
}
