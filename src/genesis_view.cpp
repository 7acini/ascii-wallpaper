#include "genesis_view.h"
#include "scene_registry.h"
#include <QDateTime>
#include <QStandardPaths>
#include <QPainter>
namespace {
ascii::BirthSession& session(){
    static ascii::BirthSession value(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation),ascii::loginSessionKey());return value;
}
}
namespace ASCII_QML_NAMESPACE {
WallpaperView::WallpaperView(QQuickItem* parent):QQuickPaintedItem(parent),splash_(this){
    settings_.birthDuration=0;setOpaquePainting(true);setAntialiasing(false);
    connect(&playback_,&ascii::Playback::frameRequested,this,&WallpaperView::render);
    connect(&splash_,&ascii::SplashGate::finished,this,[this]{prepareBirth();});
}
void WallpaperView::componentComplete(){QQuickPaintedItem::componentComplete();complete_=true;changed(true,true);}
void WallpaperView::geometryChange(const QRectF& now,const QRectF& before){
    QQuickPaintedItem::geometryChange(now,before);if(now.size()!=before.size())playback_.invalidate();
}
void WallpaperView::prepareBirth(){
    if(!complete_)return;
    const bool intro=settings_.birthDuration>0 && ascii::sceneInfo(settings_.sceneId).birth.has_value();
    if(!intro){sessionStarted_=false;playback_.setReady(true);return;}
    if(!splash_.ready()){playback_.setReady(false);splash_.start();return;}
    const double elapsed=session().elapsed(QDateTime::currentMSecsSinceEpoch(),settings_.speed==0,replay_);
    sessionStarted_=true;playback_.startBirth(elapsed);playback_.setReady(true);
}
void WallpaperView::changed(bool visual,bool resetBirth){
    settings_.sanitize();
    if(!complete_)return;
    if(sessionStarted_)session().elapsed(QDateTime::currentMSecsSinceEpoch(),settings_.speed==0,replay_);
    playback_.configure(settings_.speed,settings_.fps);
    if(resetBirth)prepareBirth();
    if(visual)playback_.invalidate();
    emit parametersChanged();
}
void WallpaperView::render(){
    if(!complete_)return;
    double progress=1;
    if(settings_.birthDuration>0 && ascii::sceneInfo(settings_.sceneId).birth){
        progress=splash_.ready()?ascii::birthProgress(playback_.birthSeconds(),settings_.birthDuration):0;
    }
    renderer_.render(ascii::sceneFor(settings_.sceneId),QSize(std::max(1,qRound(width())),std::max(1,qRound(height()))),playback_.seconds(),settings_,progress);
    update();emit frameRendered();
}
void WallpaperView::paint(QPainter* p){
    if(renderer_.frame().isNull())p->fillRect(boundingRect(),Qt::black);
    else p->drawImage(boundingRect(),renderer_.frame());
}
int WallpaperView::sceneIndex()const{return ascii::legacyIndex(settings_.sceneId);}
void WallpaperView::setCharacterSize(int v){if(v!=settings_.characterSize){settings_.characterSize=v;changed(true);}}
void WallpaperView::setSpeed(double v){if(v!=settings_.speed){settings_.speed=v;changed(false);}}
void WallpaperView::setBrightness(double v){if(v!=settings_.brightness){settings_.brightness=v;changed(true);}}
void WallpaperView::setColorPreset(int v){if(v!=settings_.palette){settings_.palette=v;changed(true);}}
void WallpaperView::setFps(int v){if(v!=settings_.fps){settings_.fps=v;changed(false);}}
void WallpaperView::setSceneId(QString v){if(!ascii::findScene(v))v="black-hole";if(v!=settings_.sceneId){settings_.sceneId=v;changed(true,true);}}
void WallpaperView::setSceneIndex(int v){setSceneId(ascii::sceneIdFromLegacy(v));}
void WallpaperView::setBirthDuration(double v){if(v!=settings_.birthDuration){settings_.birthDuration=v;changed(true,true);}}
void WallpaperView::setBirthReplay(double v){if(v!=replay_){replay_=v;changed(true,true);}}
}
