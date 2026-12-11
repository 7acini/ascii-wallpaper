#pragma once
#include "renderer.h"
#include "desktop.h"
#include <QElapsedTimer>
#include <QLabel>
#include <QTimer>
#include <QWidget>
#include <QPushButton>
namespace ascii {
class Preview : public QWidget {
    GridRenderer renderer_;
    Timeline timeline_;
    QElapsedTimer clock_;
    qint64 last_ = 0;
    QTimer timer_;
    Settings settings_;
    double frameMs_ = 0;
    bool paused_ = false;
    bool birthActive_ = false;
    double birthElapsed_ = 0;
protected:
    void paintEvent(QPaintEvent*) override;
public:
    explicit Preview(QWidget* = nullptr);
    void tick();
    void setSettings(Settings);
    void setPaused(bool);
    void replayBirth();
    const QImage& frame() const { return renderer_.frame(); }
    double seconds() const { return timeline_.seconds(); }
    double frameMs() const { return frameMs_; }
    const Grid& grid() const { return renderer_.grid(); }
};
class Window : public QWidget {
    Settings settings_;
    DesktopBackend backend_;
    Preview* preview_;
    QLabel* status_;
    QPushButton* stop_;
    QTimer configTimer_, statsTimer_;
    void changed();
public:
    explicit Window();
    Preview* preview() { return preview_; }
    bool applyWallpaper();
};
}
