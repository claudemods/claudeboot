#include "sysinfo.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QStorageInfo>
#include <QSysInfo>
#include <QVariantMap>
#include <unistd.h>

namespace sysinfo {
namespace {

QByteArray read(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return f.readAll().trimmed();
}

// DMI field, without the placeholders board makers leave in.
QString dmi(const char *name)
{
    const QString v = QString::fromUtf8(read(QStringLiteral("/sys/class/dmi/id/")
                                             + QLatin1String(name)));
    static const QRegularExpression placeholder(
        QStringLiteral("o\\.e\\.m|^default string$|^system (product name|manufacturer|version)$|^not "),
        QRegularExpression::CaseInsensitiveOption);
    return v.contains(placeholder) ? QString() : v;
}

QString joined(const QString &a, const QString &b)
{
    return QStringList{a, b}.filter(QRegularExpression(QStringLiteral("."))).join(u' ');
}

QString gib(double bytes)
{
    return QString::number(bytes / (1024.0 * 1024 * 1024), 'f', 1) + QStringLiteral(" GiB");
}

// First "key : value" line with this key, as in /proc/cpuinfo and /proc/meminfo.
QByteArray field(const QByteArray &text, const QByteArray &key)
{
    for (const QByteArray &line : text.split('\n')) {
        const int colon = line.indexOf(':');
        if (colon > 0 && line.left(colon).trimmed() == key)
            return line.mid(colon + 1).trimmed();
    }
    return {};
}

void add(QVariantList &rows, const QString &label, const QString &value)
{
    if (!value.isEmpty())
        rows.append(QVariantMap{{QStringLiteral("label"), label}, {QStringLiteral("value"), value}});
}

void section(QVariantList &out, const QString &title, const QVariantList &rows)
{
    if (!rows.isEmpty())
        out.append(QVariantMap{{QStringLiteral("title"), title}, {QStringLiteral("rows"), rows}});
}

QVariantList processor()
{
    QVariantList rows;
    const QByteArray info = read(QStringLiteral("/proc/cpuinfo"));
    add(rows, QStringLiteral("Model"), QString::fromUtf8(field(info, "model name")));

    // Cores are the distinct (package, core) pairs among the online CPUs.
    QSet<QByteArray> cores;
    const QDir cpus(QStringLiteral("/sys/devices/system/cpu"));
    for (const QString &cpu : cpus.entryList({QStringLiteral("cpu[0-9]*")}, QDir::Dirs)) {
        const QString topology = cpus.filePath(cpu) + QStringLiteral("/topology/");
        const QByteArray core = read(topology + QStringLiteral("core_id"));
        if (!core.isEmpty())
            cores.insert(read(topology + QStringLiteral("physical_package_id")) + ':' + core);
    }
    const long threads = sysconf(_SC_NPROCESSORS_ONLN);
    if (!cores.isEmpty() && threads > 0)
        add(rows, QStringLiteral("Cores / threads"),
            QStringLiteral("%1 / %2").arg(cores.size()).arg(threads));

    const double khz =
        read(QStringLiteral("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq")).toDouble();
    if (khz > 0)
        add(rows, QStringLiteral("Maximum clock"),
            QString::number(khz / 1e6, 'f', 2) + QStringLiteral(" GHz"));
    add(rows, QStringLiteral("Architecture"), QSysInfo::currentCpuArchitecture());
    return rows;
}

QVariantList graphics()
{
    QByteArray ids;
    for (const char *path : {"/usr/share/hwdata/pci.ids", "/usr/share/misc/pci.ids"}) {
        ids = read(QString::fromLatin1(path));
        if (!ids.isEmpty())
            break;
    }

    // PCI display controllers (class 03), so that a card without a driver still shows.
    QVariantList rows;
    int count = 0;
    const QDir pciDevices(QStringLiteral("/sys/bus/pci/devices"));
    for (const QString &name : pciDevices.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString dev = pciDevices.filePath(name) + u'/';
        if (!read(dev + QStringLiteral("class")).startsWith("0x03"))
            continue;
        const QByteArray vendor = read(dev + QStringLiteral("vendor"));
        const QByteArray device = read(dev + QStringLiteral("device"));
        const PciName pci = lookupPci(ids, vendor, device);
        QString text = joined(pci.vendor, pci.device);
        if (pci.device.isEmpty())
            text = joined(text, QStringLiteral("(%1:%2)").arg(QString::fromLatin1(vendor),
                                                             QString::fromLatin1(device)));
        const QString number = ++count == 1 ? QString() : QString::number(count);
        add(rows, joined(QStringLiteral("GPU"), number), text);
        const QString driver =
            QFileInfo(QFileInfo(dev + QStringLiteral("driver")).symLinkTarget()).fileName();
        add(rows, joined(QStringLiteral("Driver"), number),
            driver.isEmpty() ? QStringLiteral("None loaded") : driver);
    }
    return rows;
}

QVariantList memoryAndStorage()
{
    QVariantList rows;
    const QByteArray info = read(QStringLiteral("/proc/meminfo"));
    auto bytes = [&](const char *key) {
        return field(info, key).split(' ').value(0).toDouble() * 1024;
    };
    if (bytes("MemTotal") > 0)
        add(rows, QStringLiteral("Usable memory"), gib(bytes("MemTotal")));
    if (bytes("SwapTotal") > 0)
        add(rows, QStringLiteral("Swap"), gib(bytes("SwapTotal")));
    const QStorageInfo root = QStorageInfo::root();
    if (root.isValid() && root.bytesTotal() > 0) {
        add(rows, QStringLiteral("System drive"),
            QStringLiteral("%1 free of %2").arg(gib(root.bytesAvailable()),
                                                gib(root.bytesTotal())));
        add(rows, QStringLiteral("File system"), QString::fromUtf8(root.fileSystemType()));
    }
    return rows;
}

} // namespace

PciName lookupPci(const QByteArray &pciIds, QByteArray vendorId, QByteArray deviceId)
{
    auto normalise = [](QByteArray &id) {
        id = id.toLower();
        if (id.startsWith("0x"))
            id.remove(0, 2);
    };
    normalise(vendorId);
    normalise(deviceId);

    // The marketing name is in brackets when the database has one.
    auto shorten = [](const QByteArray &raw) {
        const QString name = QString::fromUtf8(raw).trimmed();
        const int open = name.lastIndexOf(u'[');
        const int close = name.lastIndexOf(u']');
        return open >= 0 && close > open ? name.mid(open + 1, close - open - 1) : name;
    };

    PciName result;
    bool inVendor = false;
    for (const QByteArray &line : pciIds.split('\n')) {
        if (line.isEmpty() || line.startsWith('#'))
            continue;
        if (!line.startsWith('\t')) {
            if (inVendor)
                break;
            inVendor = line.startsWith(vendorId + "  ");
            if (inVendor)
                result.vendor = shorten(line.mid(vendorId.size()));
        } else if (inVendor && line.startsWith('\t' + deviceId + "  ")) {
            result.device = shorten(line.mid(deviceId.size() + 1));
            break;
        }
    }
    return result;
}

QVariantList collect()
{
    QVariantList software;
    add(software, QStringLiteral("Operating system"), QSysInfo::prettyProductName());
    add(software, QStringLiteral("Kernel"), QStringLiteral("Linux ") + QSysInfo::kernelVersion());
    add(software, QStringLiteral("Host name"), QSysInfo::machineHostName());
    add(software, QStringLiteral("Desktop"), qEnvironmentVariable("XDG_CURRENT_DESKTOP"));
    add(software, QStringLiteral("Session"), qEnvironmentVariable("XDG_SESSION_TYPE"));
    add(software, QStringLiteral("Qt"), QString::fromLatin1(qVersion()));

    QVariantList board;
    add(board, QStringLiteral("Computer"), joined(dmi("sys_vendor"), dmi("product_name")));
    add(board, QStringLiteral("Motherboard"), joined(dmi("board_vendor"), dmi("board_name")));
    add(board, QStringLiteral("BIOS"), joined(dmi("bios_vendor"), dmi("bios_version")));
    add(board, QStringLiteral("BIOS date"), dmi("bios_date"));
    add(board, QStringLiteral("Firmware mode"),
        QFileInfo::exists(QStringLiteral("/sys/firmware/efi")) ? QStringLiteral("UEFI")
                                                               : QStringLiteral("Legacy BIOS"));

    QVariantList out;
    section(out, QStringLiteral("Processor"), processor());
    section(out, QStringLiteral("Graphics"), graphics());
    section(out, QStringLiteral("Memory and storage"), memoryAndStorage());
    section(out, QStringLiteral("Motherboard and firmware"), board);
    section(out, QStringLiteral("Software"), software);
    return out;
}

} // namespace sysinfo
