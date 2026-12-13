#pragma once
#include "renderer.h"
#include "playback.h"
#include "splash_gate.h"
#include <QQuickPaintedItem>
// Package ID and C++ namespace are versioned together to avoid Plasma's old DLL cache.
namespace ASCII_QML_NAMESPACE {
class WallpaperView : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(int characterSize READ characterSize WRITE setCharacterSize NOTIFY parametersChanged)
    Q_PROPERTY(double speed READ speed WRITE setSpeed NOTIFY parametersChanged)
    Q_PROPERTY(double brightness READ brightness WRITE setBrightness NOTIFY parametersChanged)
    Q_PROPERTY(int colorPreset READ colorPreset WRITE setColorPreset NOTIFY parametersChanged)
    Q_PROPERTY(int fps READ fps WRITE setFps NOTIFY parametersChanged)
    Q_PROPERTY(QString sceneId READ sceneId WRITE setSceneId NOTIFY parametersChanged)
    Q_PROPERTY(int sceneIndex READ sceneIndex WRITE setSceneIndex NOTIFY parametersChanged)
    Q_PROPERTY(double birthDuration READ birthDuration WRITE setBirthDuration NOTIFY parametersChanged)
    Q_PROPERTY(double birthReplay READ birthReplay WRITE setBirthReplay NOTIFY parametersChanged)
    Q_PROPERTY(quint64 generationCount READ generationCount NOTIFY frameRendered)
    Q_PROPERTY(bool timerActive READ timerActive NOTIFY frameRendered)
    Q_PROPERTY(double orbitSeconds READ orbitSeconds NOTIFY frameRendered)
    ascii::Settings settings_;
    ascii::GridRenderer renderer_;
    ascii::Playback playback_;
    ascii::SplashGate splash_;
    bool complete_=false,sessionStarted_=false;
    double replay_=0;
    void changed(bool visual,bool resetBirth=false);
    void prepareBirth();
    void render();
protected:
    void componentComplete() override;
    void geometryChange(const QRectF&,const QRectF&) override;
public:
    explicit WallpaperView(QQuickItem* parent=nullptr);
    void paint(QPainter*)override;
    int characterSize()const{return settings_.characterSize;}
    double speed()const{return settings_.speed;}
    double brightness()const{return settings_.brightness;}
    int colorPreset()const{return settings_.palette;}
    int fps()const{return settings_.fps;}
    QString sceneId()const{return settings_.sceneId;}
    int sceneIndex()const;
    double birthDuration()const{return settings_.birthDuration;}
    double birthReplay()const{return replay_;}
    quint64 generationCount()const{return renderer_.generationCount();}
    bool timerActive()const{return playback_.running();}
    double orbitSeconds()const{return playback_.seconds();}
    void setCharacterSize(int);void setSpeed(double);void setBrightness(double);
    void setColorPreset(int);void setFps(int);void setSceneId(QString);void setSceneIndex(int);
    void setBirthDuration(double);void setBirthReplay(double);
signals:
    void parametersChanged();
    void frameRendered();
};
}
