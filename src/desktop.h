#pragma once
#include "settings.h"
#include "build_config.h"
#include <QMap>
#include <QSet>
#include <QJsonArray>
#include <memory>
namespace ascii {
struct DesktopSnapshot { QMap<int,QString> plugins;QString error;bool valid()const{return error.isEmpty();} };
struct RestoreEntry {int id;QString previous,applied;};
class DesktopTransport {
public:
    virtual ~DesktopTransport()=default;
    virtual bool available()const=0;
    virtual DesktopSnapshot snapshot()=0;
    virtual QString apply(const QSet<int>& ids,const Settings&,const QString& plugin,bool setPlugin)=0;
    virtual QString restore(const QList<RestoreEntry>&)=0;
    virtual QString replay(const QSet<int>& ids,const QString& plugin)=0;
};
class DesktopBackend {
    std::shared_ptr<DesktopTransport> transport_;
    QList<RestoreEntry> previous_;
    QString journal_;
    bool writeJournal()const;
    QString loadJournal();
public:
    explicit DesktopBackend(std::shared_ptr<DesktopTransport> transport={},QString journal={});
    static QString pluginId(){return plasmaPluginId;}
    static bool ownedPlugin(const QString&);
    ~DesktopBackend();
    QString environment()const;
    bool supported()const;
    bool active()const{return !previous_.isEmpty();}
    QSet<int> pendingIds()const;
    QString apply(const Settings&,QSet<int> scope={});
    QString update(const Settings&);
    QString stop(bool forgetMissing=false);
    QString restore(bool forgetMissing=false);
    QString resume();
    QString replayBirth();
    void keepForNextLogin(){previous_.clear();}
};
}
