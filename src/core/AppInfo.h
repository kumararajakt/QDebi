#pragma once

#include <QString>

namespace QDebi {

struct AppInfo {
    static QString name();
    static QString version();
    static QString description();
    static QString libarchiveVersion();
};

} // namespace QDebi
