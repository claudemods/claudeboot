#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

class Backend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap current READ current NOTIFY dataChanged)
    Q_PROPERTY(QVariantList history READ history NOTIFY dataChanged)
    Q_PROPERTY(bool recorded READ recorded NOTIFY dataChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY dataChanged)
    Q_PROPERTY(QString osName READ osName CONSTANT)
    Q_PROPERTY(QString kernelRelease READ kernelRelease CONSTANT)
    Q_PROPERTY(QString architecture READ architecture CONSTANT)
    Q_PROPERTY(QVariantList specs READ specs NOTIFY dataChanged)
    Q_PROPERTY(qint64 uptimeSec READ uptimeSec NOTIFY uptimeChanged)

public:
    explicit Backend(QString historyPath, QObject *parent = nullptr);

    QVariantMap current() const { return m_current; }
    QVariantList history() const { return m_history; }
    bool recorded() const { return m_recorded; }
    QString problem() const { return m_problem; }
    // The running system, for records made without these fields.
    QString osName() const;
    QString kernelRelease() const;
    QString architecture() const;
    QVariantList specs() const { return m_specs; }
    qint64 uptimeSec() const { return m_uptime; }

    Q_INVOKABLE void refresh();

signals:
    void dataChanged();
    void uptimeChanged();

private:
    void tick();

    QString m_path;
    QVariantMap m_current;
    QVariantList m_history; // newest first
    QVariantList m_specs;
    bool m_recorded = false;
    QString m_problem;
    qint64 m_uptime = 0;
    qint64 m_fileStamp = 0;
    QTimer m_timer;
};
