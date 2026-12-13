#include "splash_gate.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QPointer>
namespace ascii {
SplashGate::SplashGate(QObject* parent,Query query,int timeoutMs,int pollMs):QObject(parent),query_(std::move(query)){
    timeout_.setSingleShot(true);timeout_.setInterval(timeoutMs);poll_.setInterval(pollMs);
    connect(&timeout_,&QTimer::timeout,this,&SplashGate::finish);
    connect(&poll_,&QTimer::timeout,this,&SplashGate::check);
    if(!query_)query_=[this](Reply reply){
        const auto bus=QDBusConnection::sessionBus();
        auto message=QDBusMessage::createMethodCall("org.freedesktop.systemd1","/org/freedesktop/systemd1","org.freedesktop.systemd1.Manager","GetUnit");
        message<<QString("plasma-ksplash.service");
        auto* watcher=new QDBusPendingCallWatcher(bus.asyncCall(message,1500),this);
        connect(watcher,&QDBusPendingCallWatcher::finished,this,[this,bus,reply](QDBusPendingCallWatcher* call){
            QDBusPendingReply<QDBusObjectPath> path=*call;call->deleteLater();
            if(path.isError()){reply(false,true);return;}
            auto get=QDBusMessage::createMethodCall("org.freedesktop.systemd1",path.value().path(),"org.freedesktop.DBus.Properties","Get");
            get<<QString("org.freedesktop.systemd1.Unit")<<QString("ActiveState");
            auto* next=new QDBusPendingCallWatcher(bus.asyncCall(get,1500),this);
            connect(next,&QDBusPendingCallWatcher::finished,this,[reply](QDBusPendingCallWatcher* call){
                QDBusPendingReply<QDBusVariant> state=*call;call->deleteLater();
                if(state.isError()){reply(false,true);return;}
                const auto value=state.value().variant().toString();reply(value=="active" || value=="activating",false);
            });
        });
    };
}
void SplashGate::start(){if(started_)return;started_=true;timeout_.start();poll_.start();check();}
void SplashGate::finish(){if(ready_)return;ready_=true;timeout_.stop();poll_.stop();emit finished();}
void SplashGate::check(){
    if(ready_||inFlight_)return;
    inFlight_=true;
    QPointer<SplashGate> self(this);
    query_([self](bool active,bool error){if(!self)return;self->inFlight_=false;if(error||!active)self->finish();});
}
}
