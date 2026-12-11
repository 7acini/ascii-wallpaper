#include "renderer.h"
#include "art_scene.h"
#include <QElapsedTimer>
#include <QPainter>
#include <QQmlExtensionPlugin>
#include <QQuickPaintedItem>
#include <QTimer>
#include <QDateTime>
#include <QStandardPaths>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusObjectPath>

class GenesisView : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(int characterSize MEMBER characterSize_ NOTIFY parametersChanged)
    Q_PROPERTY(double speed MEMBER speed_ NOTIFY parametersChanged)
    Q_PROPERTY(double brightness MEMBER brightness_ NOTIFY parametersChanged)
    Q_PROPERTY(int colorPreset MEMBER palette_ NOTIFY parametersChanged)
    Q_PROPERTY(int fps MEMBER fps_ NOTIFY parametersChanged)
    Q_PROPERTY(int sceneIndex MEMBER scene_ NOTIFY parametersChanged)
    Q_PROPERTY(double birthDuration MEMBER duration_ NOTIFY parametersChanged)
    Q_PROPERTY(double birthReplay MEMBER replay_ NOTIFY parametersChanged)
    int characterSize_=13, palette_=0, fps_=30;
    double speed_=1, brightness_=1;
    int scene_=0;
    double duration_=0,replay_=0,pauseAt_=0,pauseOffset_=0,epoch_=0;
    bool splashDone_=false,paused_=false;
    qint64 lastSplashCheck_=-1000;
    ascii::GridRenderer renderer_;
    ascii::Timeline timeline_;
    QElapsedTimer clock_;
    qint64 last_=0;
    QTimer timer_;
public:
    explicit GenesisView(QQuickItem* parent=nullptr):QQuickPaintedItem(parent) {
        setOpaquePainting(true); setAntialiasing(false); clock_.start();
        timer_.setTimerType(Qt::PreciseTimer);
        connect(&timer_,&QTimer::timeout,this,[this]{
            const auto now=clock_.nsecsElapsed();
            timeline_.advance((now-last_)/1e9,std::clamp(speed_,0.0,3.0)); last_=now;
            update();
        });
        connect(this,&GenesisView::parametersChanged,this,[this]{timer_.setInterval(static_cast<int>(std::ceil(1000.0/std::clamp(fps_,10,60))));update();});
        timer_.start(34);
    }
    void paint(QPainter* painter) override {
        ascii::Settings s; s.characterSize=characterSize_;s.speed=speed_;s.brightness=brightness_;s.palette=palette_;s.fps=fps_;s.sanitize();
        s.scene=scene_;
        double progress=1;
        if(duration_>0) {
            // Keep the persisted wallpaper black while Plasma's splash is active.
            if(!splashDone_ && clock_.elapsed()-lastSplashCheck_>250) {
                lastSplashCheck_=clock_.elapsed();
                QDBusInterface manager("org.freedesktop.systemd1","/org/freedesktop/systemd1","org.freedesktop.systemd1.Manager");
                QDBusReply<QDBusObjectPath> path=manager.call("GetUnit","plasma-ksplash.service");
                QString state;
                if(path.isValid()) {
                    QDBusInterface unit("org.freedesktop.systemd1",path.value().path(),"org.freedesktop.systemd1.Unit");
                    state=unit.property("ActiveState").toString();
                }
                splashDone_=state!="active" && state!="activating";
            }
            if(!splashDone_)progress=0;
            else {
                static ascii::BirthSession session(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation),ascii::loginSessionKey());
                const double now=QDateTime::currentMSecsSinceEpoch();
                const double start=session.start(now,replay_);
                if(start!=epoch_) {epoch_=start;pauseOffset_=0;pauseAt_=now;paused_=s.speed==0;}
                if((s.speed==0)!=paused_) {
                    if(s.speed==0)pauseAt_=now;else pauseOffset_+=now-pauseAt_;
                    paused_=s.speed==0;
                }
                progress=ascii::birthProgress(((paused_?pauseAt_:now)-start-pauseOffset_)/1000.,duration_);
            }
        }
        painter->drawImage(QPoint(0,0),renderer_.render(ascii::sceneFor(scene_),QSize(qRound(width()),qRound(height())),timeline_.seconds(),s,progress));
    }
signals:
    void parametersChanged();
};
class GenesisPlugin : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)
public:
    void registerTypes(const char* uri) override { qmlRegisterType<GenesisView>(uri,1,0,"GenesisView"); }
};
#include "qmlplugin.moc"
