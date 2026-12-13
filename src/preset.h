#pragma once
#include "settings.h"
#include <QJsonObject>
namespace ascii {
QJsonObject exportPreset(const Settings&);
bool importPreset(const QJsonObject&,Settings& destination,QString& error);
bool readPreset(const QString& path,Settings& destination,QString& error);
bool writePreset(const QString& path,const Settings&,QString& error);
}
