#include "renderer.h"
#include "art_scene.h"
#include <QElapsedTimer>
#include <QPainter>
#include <QQmlExtensionPlugin>
#include <QQuickPaintedItem>
#include <QTimer>

class AsciiView : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(int characterSize MEMBER characterSize_ NOTIFY parametersChanged)
    Q_PROPERTY(double speed MEMBER speed_ NOTIFY parametersChanged)
    Q_PROPERTY(double brightness MEMBER brightness_ NOTIFY parametersChanged)
    Q_PROPERTY(int colorPreset MEMBER palette_ NOTIFY parametersChanged)
    Q_PROPERTY(int fps MEMBER fps_ NOTIFY parametersChanged)
    Q_PROPERTY(int sceneIndex MEMBER scene_ NOTIFY parametersChanged)
    int characterSize_=13, palette_=0, fps_=30;
    double speed_=1, brightness_=1;
    int scene_=0;
    ascii::GridRenderer renderer_;
    ascii::Timeline timeline_;
    QElapsedTimer clock_;
    qint64 last_=0;
    QTimer timer_;
public:
    explicit AsciiView(QQuickItem* parent=nullptr):QQuickPaintedItem(parent) {
        setOpaquePainting(true); setAntialiasing(false); clock_.start();
        timer_.setTimerType(Qt::PreciseTimer);
        connect(&timer_,&QTimer::timeout,this,[this]{
            const auto now=clock_.nsecsElapsed();
            timeline_.advance((now-last_)/1e9,std::clamp(speed_,0.0,3.0)); last_=now;
            update();
        });
        connect(this,&AsciiView::parametersChanged,this,[this]{timer_.setInterval(static_cast<int>(std::ceil(1000.0/std::clamp(fps_,10,60))));update();});
        timer_.start(34);
    }
    void paint(QPainter* painter) override {
        ascii::Settings s; s.characterSize=characterSize_;s.speed=speed_;s.brightness=brightness_;s.palette=palette_;s.fps=fps_;s.sanitize();
        painter->drawImage(QPoint(0,0),renderer_.render(ascii::sceneFor(scene_),QSize(qRound(width()),qRound(height())),timeline_.seconds(),s));
    }
signals:
    void parametersChanged();
};
class AsciiPlugin : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)
public:
    void registerTypes(const char* uri) override { qmlRegisterType<AsciiView>(uri,1,0,"AsciiView"); }
};
#include "qmlplugin.moc"
