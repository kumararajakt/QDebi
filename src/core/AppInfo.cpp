#include "core/AppInfo.h"

#include <archive.h>

namespace QDebi {

QString AppInfo::name() {
    return QStringLiteral("QDebi");
}

QString AppInfo::version() {
#ifdef QDEBI_VERSION_STRING
    return QStringLiteral(QDEBI_VERSION_STRING);
#else
    return QStringLiteral("0.1.0");
#endif
}

QString AppInfo::description() {
    return QStringLiteral("Qt 6 Debian (.deb) Package Installer");
}

QString AppInfo::libarchiveVersion() {
    return QString::fromUtf8(archive_version_string());
}

} // namespace QDebi
