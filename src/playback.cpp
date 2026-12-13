#include "playback.h"
#include <algorithm>
#include <cmath>
namespace ascii {
Playback::Playback(QObject* parent):QObject(parent){
    delta_.start();timer_.setTimerType(Qt::PreciseTimer);timer_.setInterval(34);
    connect(&timer_,&QTimer::timeout,this,&Playback::flush);schedule();
}
void Playback::schedule(){
    const bool wanted=ready_ && !paused_ && speed_>0;
    if(wanted!=timer_.isActive()){delta_.restart();if(wanted)timer_.start();else timer_.stop();}
}
void Playback::configure(double speed,int fps,bool paused){
    speed_=std::clamp(speed,0.,3.);paused_=paused;
    const int interval=int(std::ceil(1000./std::clamp(fps,10,60)));
    if(timer_.interval()!=interval)timer_.setInterval(interval);
    schedule();
}
void Playback::setReady(bool ready){ready_=ready;schedule();invalidate();}
void Playback::startBirth(double elapsed){birth_=std::max(0.,elapsed);delta_.restart();invalidate();}
void Playback::invalidate(){
    dirty_=true;
    if(!queued_){queued_=true;QTimer::singleShot(0,this,[this]{queued_=false;flush();});}
}
void Playback::flush(){
    if(!dirty_ && !timer_.isActive())return;
    const double elapsed=delta_.nsecsElapsed()/1e9;delta_.restart();
    if(timer_.isActive()){orbit_+=elapsed*speed_;birth_+=elapsed;}
    dirty_=false;emit frameRequested();
}
}
