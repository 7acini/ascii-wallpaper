#pragma once
#include "renderer.h"
#include "desktop.h"
#include <QElapsedTimer>
#include <QLabel>
#include <QTimer>
#include <QWidget>
#include <QPushButton>
#include "playback.h"
namespace ascii {
class Preview : public QWidget {
    GridRenderer renderer_;
    Playback playback_;
    Settings settings_;
    double frameMs_ = 0;
    bool paused_ = false;
    bool birthActive_ = false;
    void resizeEvent(QResizeEvent*) override;
protected:
    void paintEvent(QPaintEvent*) override;
public:
    explicit Preview(QWidget* = nullptr);
    void tick();
    void setSettings(Settings);
    void setPaused(bool);
    void replayBirth();
    const QImage& frame() const { return renderer_.frame(); }
    double seconds() const { return playback_.seconds(); }
    double frameMs() const { return frameMs_; }
    const Grid& grid() const { return renderer_.grid(); }
    quint64 generationCount()const{return renderer_.generationCount();}
    bool timerActive()const{return playback_.running();}
};
class Window : public QWidget {
    Settings settings_;
    DesktopBackend backend_;
    Preview* preview_;
    QLabel* status_;
    QPushButton* stop_;
    QTimer configTimer_, statsTimer_;
    void changed();
    void syncControls();
public:
    explicit Window();
    Preview* preview() { return preview_; }
    bool applyWallpaper();
    bool importFrom(const QString&);
    bool exportTo(const QString&);
};
}
