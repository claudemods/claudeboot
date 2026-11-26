#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <optional>

namespace boot {

inline constexpr auto DefaultHistoryPath = "/var/lib/claudeboot/history.json";
inline constexpr int MaxHistory = 1000;

// Raw systemd manager timestamps, microseconds. Firmware and loader count
// backwards from kernel start; the others count forwards from it.
struct Timestamps {
    quint64 firmware = 0;
    quint64 loader = 0;
    quint64 initrd = 0;
    quint64 userspace = 0;
    quint64 finish = 0;
    quint64 kernelRealtime = 0;
};

struct Record {
    QString bootId;
    qint64 bootedAtMs = 0;     // wall clock at kernel start, ms since epoch
    QString os;                // distribution name from os-release
    QString kernel;            // kernel release, without the "Linux" prefix
    double biosSec = -1;       // "Last BIOS time"; negative when unavailable
    QString biosSource;        // "acpi-fpdt", "systemd" or empty
    double firmwareSec = 0;
    double loaderSec = 0;
    double kernelSec = 0;
    double initrdSec = 0;
    double userspaceSec = 0;
    double totalSec = 0;

    QJsonObject toJson() const;
    static Record fromJson(const QJsonObject &o);
};

// Pure calculation, same phase arithmetic as systemd-analyze.
// fpdtLaunchNs is the ACPI FPDT "OS loader start" value, 0 if unreadable.
Record compute(const Timestamps &t, quint64 fpdtLaunchNs);

// Reads the running boot. Returns nothing while startup is still in progress
// (finished == false) or when systemd cannot be queried (error set).
std::optional<Record> readCurrent(bool *finished, QString *error);

// A missing file is an empty history; an unreadable or invalid one is an error.
bool loadHistory(const QString &path, QJsonArray *out, QString *error);

// Adds or replaces the entry for record.bootId and writes the file atomically.
bool appendHistory(const QString &path, const Record &record, QString *error);

} // namespace boot
