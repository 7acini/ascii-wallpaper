#pragma once
#include <QObject>
#include <QTimer>
#include <functional>
namespace ascii {
class SplashGate : public QObject {
    Q_OBJECT
public:
    using Reply=std::function<void(bool active,bool error)>;
    using Query=std::function<void(Reply)>;
    explicit SplashGate(QObject* parent=nullptr,Query query={},int timeoutMs=5000,int pollMs=250);
    void start();
    bool ready()const{return ready_;}
signals:
    void finished();
private:
    QTimer timeout_,poll_;
    Query query_;
    bool ready_=false,started_=false,inFlight_=false;
    void check();
    void finish();
};
}
