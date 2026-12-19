#pragma once

#include <QList>
#include <QPair>
#include <QString>

struct AppContext;

namespace SystemInfo {
using Entry = QPair<QString, QString>; // label, value
QList<Entry> collect(const AppContext &ctx); // blocking, a few hundred ms at most
}
