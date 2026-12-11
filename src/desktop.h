#pragma once
#include "settings.h"
#include <QJsonArray>
#include <QString>
namespace ascii {
class DesktopBackend {
    QJsonArray previous_;
    QString script(const QString&, bool* ok = nullptr) const;
    QString configScript(const Settings&) const;
    bool writeJournal() const;
public:
    static QString pluginId() { return "org.ascii.blackhole.genesis"; }
    ~DesktopBackend();
    QString environment() const;
    bool supported() const;
    bool active() const { return !previous_.isEmpty(); }
    QString apply(const Settings&); // Empty means success.
    QString update(const Settings&);
    QString stop();
    QString restore();
    QString resume();
    QString replayBirth();
    void keepForNextLogin() { previous_=QJsonArray(); }
};
}
