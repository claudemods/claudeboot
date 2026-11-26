#pragma once

#include <QByteArray>
#include <QString>
#include <QVariantList>

namespace sysinfo {

struct PciName {
    QString vendor;
    QString device;
};

// Looks up four digit hex ids in the text of a pci.ids database.
PciName lookupPci(const QByteArray &pciIds, QByteArray vendorId, QByteArray deviceId);

// Hardware and software summary as sections:
// [{ title, rows: [{ label, value }] }]. Rows without data are left out.
// Everything is readable without root; serial numbers are never read.
QVariantList collect();

} // namespace sysinfo
