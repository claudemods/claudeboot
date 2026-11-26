#include "bootrecord.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSysInfo>

namespace boot {
namespace {

QByteArray readSmallFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return f.readAll().trimmed();
}

double usToSec(quint64 us) { return double(us) / 1e6; }

double span(quint64 from, quint64 to) { return to > from ? usToSec(to - from) : 0.0; }

} // namespace

QJsonObject Record::toJson() const
{
    return {
        {"bootId", bootId},
        {"bootedAtMs", bootedAtMs},
        {"os", os},
        {"kernel", kernel},
        {"biosSec", biosSec},
        {"biosSource", biosSource},
        {"firmwareSec", firmwareSec},
        {"loaderSec", loaderSec},
        {"kernelSec", kernelSec},
        {"initrdSec", initrdSec},
        {"userspaceSec", userspaceSec},
        {"totalSec", totalSec},
    };
}

Record Record::fromJson(const QJsonObject &o)
{
    Record r;
    r.bootId = o["bootId"].toString();
    r.bootedAtMs = o["bootedAtMs"].toInteger();
    r.os = o["os"].toString();
    r.kernel = o["kernel"].toString();
    r.biosSec = o["biosSec"].toDouble(-1);
    r.biosSource = o["biosSource"].toString();
    r.firmwareSec = o["firmwareSec"].toDouble();
    r.loaderSec = o["loaderSec"].toDouble();
    r.kernelSec = o["kernelSec"].toDouble();
    r.initrdSec = o["initrdSec"].toDouble();
    r.userspaceSec = o["userspaceSec"].toDouble();
    r.totalSec = o["totalSec"].toDouble();
    return r;
}

Record compute(const Timestamps &t, quint64 fpdtLaunchNs)
{
    Record r;
    r.firmwareSec = span(t.loader, t.firmware);
    r.loaderSec = usToSec(t.loader);
    r.kernelSec = usToSec(t.initrd ? t.initrd : t.userspace);
    r.initrdSec = t.initrd ? span(t.initrd, t.userspace) : 0.0;
    r.userspaceSec = span(t.userspace, t.finish);
    r.totalSec = usToSec(t.firmware) + usToSec(t.finish);

    // Windows takes "Last BIOS time" from the ACPI Firmware Performance Data
    // Table. Ignore values that cannot be real (zero, or over an hour).
    const double fpdtSec = double(fpdtLaunchNs) / 1e9;
    if (fpdtSec > 0 && fpdtSec < 3600) {
        r.biosSec = fpdtSec;
        r.biosSource = QStringLiteral("acpi-fpdt");
    } else if (r.firmwareSec > 0) {
        r.biosSec = r.firmwareSec;
        r.biosSource = QStringLiteral("systemd");
    }
    return r;
}

std::optional<Record> readCurrent(bool *finished, QString *error)
{
    *finished = false;
    QDBusInterface props(QStringLiteral("org.freedesktop.systemd1"),
                         QStringLiteral("/org/freedesktop/systemd1"),
                         QStringLiteral("org.freedesktop.DBus.Properties"),
                         QDBusConnection::systemBus());

    bool ok = true;
    auto get = [&](const char *name) -> quint64 {
        if (!ok)
            return 0;
        QDBusReply<QDBusVariant> reply = props.call(
            QStringLiteral("Get"), QStringLiteral("org.freedesktop.systemd1.Manager"),
            QString::fromLatin1(name));
        if (!reply.isValid()) {
            ok = false;
            *error = QStringLiteral("cannot read %1 from systemd: %2")
                         .arg(QLatin1String(name), reply.error().message());
            return 0;
        }
        return reply.value().variant().toULongLong();
    };

    Timestamps t;
    t.finish = get("FinishTimestampMonotonic");
    t.firmware = get("FirmwareTimestampMonotonic");
    t.loader = get("LoaderTimestampMonotonic");
    t.initrd = get("InitRDTimestampMonotonic");
    t.userspace = get("UserspaceTimestampMonotonic");
    t.kernelRealtime = get("KernelTimestamp");
    if (!ok || t.finish == 0)
        return std::nullopt;
    *finished = true;

    // If this is unreadable (restricted permissions, no table) systemd's figure is used.
    const quint64 fpdt =
        readSmallFile(QStringLiteral("/sys/firmware/acpi/fpdt/boot/bootloader_launch_ns"))
            .toULongLong();

    Record r = compute(t, fpdt);
    r.bootId = QString::fromLatin1(readSmallFile(QStringLiteral("/proc/sys/kernel/random/boot_id")));
    r.bootedAtMs = qint64(t.kernelRealtime / 1000);
    r.os = QSysInfo::prettyProductName();
    r.kernel = QSysInfo::kernelVersion();
    if (r.bootId.isEmpty()) {
        *error = QStringLiteral("cannot read the boot id");
        return std::nullopt;
    }
    return r;
}

bool loadHistory(const QString &path, QJsonArray *out, QString *error)
{
    *out = {};
    QFile f(path);
    if (!f.exists())
        return true;
    if (!f.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("cannot open %1: %2").arg(path, f.errorString());
        return false;
    }
    QJsonParseError parse;
    const auto doc = QJsonDocument::fromJson(f.readAll(), &parse);
    if (parse.error != QJsonParseError::NoError || !doc.isObject()
        || !doc.object()["boots"].isArray()) {
        *error = QStringLiteral("%1 is not a valid history file").arg(path);
        return false;
    }
    *out = doc.object()["boots"].toArray();
    return true;
}

bool appendHistory(const QString &path, const Record &record, QString *error)
{
    QJsonArray boots;
    if (!loadHistory(path, &boots, error)) {
        // Keep the damaged file for inspection and start over.
        const QString aside = path + QStringLiteral(".corrupt");
        QFile::remove(aside);
        if (!QFile::rename(path, aside))
            return false;
        error->clear();
        boots = {};
    }

    QJsonObject entry = record.toJson();
    bool replaced = false;
    for (qsizetype i = 0; i < boots.size(); ++i) {
        if (boots[i].toObject()["bootId"].toString() == record.bootId) {
            boots[i] = entry;
            replaced = true;
            break;
        }
    }
    if (!replaced)
        boots.append(entry);
    while (boots.size() > MaxHistory)
        boots.removeFirst();

    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        *error = QStringLiteral("cannot create the directory for %1").arg(path);
        return false;
    }
    QSaveFile f(path);
    const QByteArray data =
        QJsonDocument(QJsonObject{{"version", 1}, {"boots", boots}}).toJson();
    if (!f.open(QIODevice::WriteOnly) || f.write(data) != data.size()
        || !f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup
                             | QFile::ReadOther)
        || !f.commit()) {
        *error = QStringLiteral("cannot write %1: %2").arg(path, f.errorString());
        return false;
    }
    return true;
}

} // namespace boot
