#include "backend.h"
#include "bootrecord.h"
#include "sysinfo.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QSysInfo>
#include <algorithm>

namespace {

qint64 fileStamp(const QString &path)
{
    const QFileInfo info(path);
    return info.exists() ? info.lastModified().toMSecsSinceEpoch() : 0;
}

} // namespace

Backend::Backend(QString historyPath, QObject *parent)
    : QObject(parent), m_path(std::move(historyPath))
{
    connect(&m_timer, &QTimer::timeout, this, &Backend::tick);
    m_timer.start(1000);
    refresh();
    tick();
}

QString Backend::osName() const { return QSysInfo::prettyProductName(); }
QString Backend::kernelRelease() const { return QSysInfo::kernelVersion(); }
QString Backend::architecture() const { return QSysInfo::currentCpuArchitecture(); }

void Backend::refresh()
{
    m_problem.clear();
    m_fileStamp = fileStamp(m_path);

    QJsonArray boots;
    QString error;
    if (!boot::loadHistory(m_path, &boots, &error))
        m_problem = error;

    bool finished = false;
    QString liveError;
    const auto live = boot::readCurrent(&finished, &liveError);

    // Prefer the recorder's entry for this boot; live values are only a fallback.
    m_current.clear();
    m_recorded = false;
    m_history.clear();
    for (const auto &value : std::as_const(boots)) {
        const QJsonObject o = value.toObject();
        QVariantMap entry = o.toVariantMap();
        const bool isCurrent = live && o["bootId"].toString() == live->bootId;
        entry[QStringLiteral("isCurrent")] = isCurrent;
        if (isCurrent) {
            m_current = entry;
            m_recorded = true;
        }
        m_history.prepend(entry);
    }
    std::stable_sort(m_history.begin(), m_history.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap()["bootedAtMs"].toLongLong() > b.toMap()["bootedAtMs"].toLongLong();
    });

    if (!m_recorded && live)
        m_current = live->toJson().toVariantMap();
    if (m_current.isEmpty() && m_problem.isEmpty()) {
        m_problem = liveError.isEmpty()
                        ? QStringLiteral("Startup is still in progress.")
                        : liveError;
    }
    m_specs = sysinfo::collect();
    emit dataChanged();
}

void Backend::tick()
{
    QFile f(QStringLiteral("/proc/uptime"));
    if (f.open(QIODevice::ReadOnly)) {
        const qint64 up = qint64(f.readAll().split(' ').value(0).toDouble());
        if (up != m_uptime) {
            m_uptime = up;
            emit uptimeChanged();
        }
    }
    // Pick up new records, and retry while the boot is still finishing.
    if (fileStamp(m_path) != m_fileStamp || (m_current.isEmpty() && m_uptime % 5 == 0))
        refresh();
}
