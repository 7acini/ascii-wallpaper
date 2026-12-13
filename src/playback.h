#pragma once
#include <QObject>
#include <QElapsedTimer>
#include <QTimer>
namespace ascii {
// Animation scheduling is independent of paint/expose requests.
class Playback : public QObject {
    Q_OBJECT
    QTimer timer_;
    QElapsedTimer delta_;
    double speed_=1,orbit_=0,birth_=0;
    bool paused_=false,ready_=true,dirty_=true,queued_=false;
    void schedule();
public:
    explicit Playback(QObject* parent=nullptr);
    void configure(double speed,int fps,bool paused=false);
    void setReady(bool ready);
    void startBirth(double elapsed=0);
    void invalidate();
    void flush();
    bool running()const{return timer_.isActive();}
    double seconds()const{return orbit_;}
    double birthSeconds()const{return birth_;}
signals:
    void frameRequested();
};
}
