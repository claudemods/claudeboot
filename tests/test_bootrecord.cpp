#include "bootrecord.h"
#include "sysinfo.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class TestBootRecord : public QObject
{
    Q_OBJECT
    // Values read from a real systemd 262 machine.
    const boot::Timestamps m_t{110917107, 87589627, 2438947, 4479718, 8537844, 0};

private slots:
    void phasesMatchSystemdAnalyze()
    {
        const auto r = boot::compute(m_t, 0);
        QCOMPARE(qRound(r.firmwareSec * 1000), 23327);
        QCOMPARE(qRound(r.loaderSec * 1000), 87590);
        QCOMPARE(qRound(r.kernelSec * 1000), 2439);
        QCOMPARE(qRound(r.initrdSec * 1000), 2041);
        QCOMPARE(qRound(r.userspaceSec * 1000), 4058);
        QCOMPARE(qRound(r.totalSec * 1000), 119455);
        QCOMPARE(r.biosSource, "systemd");
        QCOMPARE(r.biosSec, r.firmwareSec);
    }
    void firmwareTablePreferred()
    {
        const auto r = boot::compute(m_t, 12'500'000'000ULL);
        QCOMPARE(r.biosSec, 12.5);
        QCOMPARE(r.biosSource, "acpi-fpdt");
    }
    void noInitrdNoFirmware()
    {
        const auto r = boot::compute({0, 0, 0, 3000000, 5000000, 0}, 0);
        QCOMPARE(r.kernelSec, 3.0);
        QCOMPARE(r.initrdSec, 0.0);
        QCOMPARE(r.userspaceSec, 2.0);
        QVERIFY(r.biosSec < 0);
        QVERIFY(r.biosSource.isEmpty());
    }
    void pciNames()
    {
        const QByteArray ids = "# comment\n"
                               "1002  Advanced Micro Devices, Inc. [AMD/ATI]\n"
                               "\t73df  Navi 22 [Radeon RX 6700 XT]\n"
                               "\t\t1002 0e36  Subsystem\n"
                               "10de  NVIDIA Corporation\n"
                               "\t2504  GA106 [GeForce RTX 3060]\n";
        const auto amd = sysinfo::lookupPci(ids, "0x1002", "0x73DF");
        QCOMPARE(amd.vendor, "AMD/ATI");
        QCOMPARE(amd.device, "Radeon RX 6700 XT");
        // A device listed under another vendor must not match.
        QVERIFY(sysinfo::lookupPci(ids, "0x1002", "0x2504").device.isEmpty());
        QCOMPARE(sysinfo::lookupPci(ids, "0x10de", "0x2504").vendor, "NVIDIA Corporation");
        QVERIFY(sysinfo::lookupPci(ids, "0xffff", "0x0000").vendor.isEmpty());
    }
    void historyDeduplicatesAndRecovers()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("sub/history.json");
        QString error;
        QJsonArray boots;
        auto r = boot::compute(m_t, 0);
        r.bootId = "a";
        QVERIFY(boot::appendHistory(path, r, &error));
        QVERIFY(boot::appendHistory(path, r, &error));
        r.bootId = "b";
        r.os = "Debian GNU/Linux 13 (trixie)";
        r.kernel = "6.12.0-1-amd64";
        QVERIFY(boot::appendHistory(path, r, &error));
        QVERIFY(boot::loadHistory(path, &boots, &error));
        QCOMPARE(boots.size(), 2);
        QCOMPARE(boot::Record::fromJson(boots[1].toObject()).totalSec, r.totalSec);
        const auto second = boot::Record::fromJson(boots[1].toObject());
        QCOMPARE(second.os, r.os);
        QCOMPARE(second.kernel, r.kernel);
        QVERIFY(QFile::permissions(path).testFlag(QFile::ReadOther));

        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("garbage");
        f.close();
        QVERIFY(!boot::loadHistory(path, &boots, &error));
        QVERIFY(boot::appendHistory(path, r, &error));
        QVERIFY(QFile::exists(path + ".corrupt"));
        QVERIFY(boot::loadHistory(path, &boots, &error));
        QCOMPARE(boots.size(), 1);
    }
};

QTEST_GUILESS_MAIN(TestBootRecord)
#include "test_bootrecord.moc"
