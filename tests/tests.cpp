#include "scene.h"
#include "renderer.h"
#include "settings.h"
#include "window.h"
#include "art_scene.h"
#include <QtTest>
#include <QTemporaryDir>
#include <QSettings>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickPaintedItem>
#include <QPainter>
#include <QProcess>
#include <QScopeGuard>
using namespace ascii;
class Tests:public QObject {
    Q_OBJECT
    QTemporaryDir config_;
private slots:
    void initTestCase() {
        QCoreApplication::setOrganizationName("AsciiWallpapersTests");
        QCoreApplication::setApplicationName("tests");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QVERIFY(config_.isValid());
        QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,config_.path());
        QSettings().clear();
    }
    void coherentFilaments() {
        // Following the analytic angular flow preserves a material point's brightness.
        for(double r:{0.95,1.2,1.8,2.2}) for(double a:{-2.,0.,1.4}) {
            const double t=0.37;
            QVERIFY(std::abs(BlackHole::filament(r,a,0)-BlackHole::filament(r,a+BlackHole::angularSpeed(r)*t,t))<1e-10);
        }
        QVERIFY(BlackHole::angularSpeed(1)>BlackHole::angularSpeed(2));
    }
    void pauseAndSpeed() {
        Timeline a,b; a.advance(1,1);b.advance(.5,2);QCOMPARE(a.seconds(),b.seconds());
        a.advance(500,0);QCOMPARE(a.seconds(),1.);
        Preview p;p.resize(900,500);Settings s;s.speed=0;p.setSettings(s);p.tick();
        const auto frame=p.frame().copy();const double time=p.seconds();QTest::qWait(110);p.tick();
        QCOMPARE(p.seconds(),time);QCOMPARE(p.frame(),frame);
        s.speed=2;p.setSettings(s);const double start=p.seconds();QTest::qWait(120);p.tick();
        QVERIFY(p.seconds()-start>0.20);QVERIFY(p.seconds()-start<0.50);
    }
    void silhouetteAndResize() {
        BlackHole scene;GridRenderer renderer;Settings settings;
        for(QSize size:{QSize(640,360),QSize(1200,720),QSize(1920,1080)}) {
            renderer.render(scene,size,0,settings);const Grid first=renderer.grid();
            const int columns=first.columns;QVERIFY(columns>20);QVERIFY(first.rows>10);
            QCOMPARE(first.cells[(first.rows/2)*columns+columns/2].glyph,' ');
            renderer.render(scene,size,.15,settings);
            int changed=0,visible=0;
            for(size_t i=0;i<first.cells.size();++i) {
                const char c=renderer.grid().cells[i].glyph;QVERIFY(c>=32 && c<=126);
                changed+=c!=first.cells[i].glyph;visible+=c!=' ';
            }
            QVERIFY(changed>10);QVERIFY(visible>100);
            QCOMPARE(renderer.render(scene,size,.15,settings),renderer.render(scene,size,.15,settings));
        }
    }
    void persistenceThroughWindow() {
        { Window w;
          w.findChild<QSpinBox*>("characters")->setValue(18);
          w.findChild<QDoubleSpinBox*>("speed")->setValue(.7);
          w.findChild<QDoubleSpinBox*>("brightness")->setValue(1.4);
          w.findChild<QComboBox*>("palette")->setCurrentIndex(1);
          w.findChild<QComboBox*>("scene")->setCurrentIndex(1);
          w.findChild<QSpinBox*>("fps")->setValue(45); }
        { Window w;
          QCOMPARE(w.findChild<QSpinBox*>("characters")->value(),18);
          QCOMPARE(w.findChild<QDoubleSpinBox*>("speed")->value(),.7);
          QCOMPARE(w.findChild<QDoubleSpinBox*>("brightness")->value(),1.4);
          QCOMPARE(w.findChild<QComboBox*>("palette")->currentIndex(),1);
          QCOMPARE(w.findChild<QComboBox*>("scene")->currentIndex(),1);
          QCOMPARE(w.findChild<QSpinBox*>("fps")->value(),45); }
        QProcess child;
        child.start(QCoreApplication::applicationFilePath(),{"--settings-probe",config_.path()});
        QVERIFY(child.waitForFinished(5000));
        QCOMPARE(child.exitStatus(),QProcess::NormalExit);
        QCOMPARE(child.exitCode(),0);
    }
    void nativePlugin() {
        QQmlEngine engine;QQmlComponent component(&engine);
        const auto module=QUrl::fromLocalFile(QString(PLASMA_PACKAGE_PATH)+"/contents/ui/AsciiGenesis").toString();
        component.setData(("import QtQuick\nimport \""+module+"\" as Ascii\nAscii.GenesisView { width:800; height:480; speed:0; sceneIndex:1 }").toUtf8(),QUrl());
        QVERIFY2(component.isReady(),qPrintable(component.errorString()));
        std::unique_ptr<QObject> object(component.create());QVERIFY(object);
        auto* item=qobject_cast<QQuickPaintedItem*>(object.get());QVERIFY(item);
        QImage first(800,480,QImage::Format_RGB32);{QPainter p(&first);item->paint(&p);}
        QTest::qWait(90);
        QImage frozen(800,480,QImage::Format_RGB32);{QPainter p(&frozen);item->paint(&p);}
        QCOMPARE(first,frozen);
        QVERIFY(item->setProperty("speed",2.0));QTest::qWait(200);
        QImage moving(800,480,QImage::Format_RGB32);{QPainter p(&moving);item->paint(&p);}
        QVERIFY(first!=moving);
        QVERIFY(item->setProperty("colorPreset",1));
        QImage amber(800,480,QImage::Format_RGB32);{QPainter p(&amber);item->paint(&p);}
        QVERIFY(moving!=amber);
    }
    void animatedArt() {
        ArtBlackHole scene;QVERIFY(scene.valid());GridRenderer renderer;Settings s;s.scene=1;s.characterSize=9;s.brightness=1.3;
        QDir().mkpath("artifacts");
        for(QSize size:{QSize(640,360),QSize(1920,1080)}) {
            for(int palette:{0,1}) {
                s.palette=palette;
                const auto first=renderer.render(scene,size,0,s).copy();
                const auto frozen=renderer.render(scene,size,0,s).copy();QCOMPARE(first,frozen);
                const auto next=renderer.render(scene,size,1,s).copy();QVERIFY(first!=next);
                const Grid grid=renderer.grid();
                QCOMPARE(grid.cells[int(grid.rows*.30)*grid.columns+int(grid.columns*.84)].glyph,' ');
                int lit=0;for(const auto& cell:grid.cells){QVERIFY(cell.glyph>=32 && cell.glyph<=126);lit+=cell.glyph!=' ';}
                QVERIFY(lit>100);
                next.save(QString("artifacts/art-%1-%2.png").arg(size.width()).arg(palette));
            }
        }
        Preview p;p.resize(960,540);s.speed=0;p.setSettings(s);const auto frame=p.frame().copy();QTest::qWait(100);p.tick();QCOMPARE(p.frame(),frame);
        s.speed=1;p.setSettings(s);QTest::qWait(180);p.tick();QVERIFY(p.frame()!=frame);
        s.palette=1;QElapsedTimer clock;clock.start();
        for(int i=0;i<60;++i)renderer.render(scene,{1920,1080},i/30.,s);
        qInfo()<<"Art 1920x1080 mean generation + raster ms:"<<clock.nsecsElapsed()/1e6/60;
    }
    void birthFormation() {
        Settings s;s.scene=1;s.palette=1;s.characterSize=9;s.brightness=1.3;
        ArtBlackHole scene;GridRenderer renderer;QDir().mkpath("artifacts");
        const auto black=renderer.render(scene,{960,540},0,s,0).copy();
        for(int y=0;y<black.height();++y)for(int x=0;x<black.width();++x)QCOMPARE(black.pixelColor(x,y),QColor(Qt::black));
        int index=0;
        for(double p:{0.,.15,.35,.65,.90,1.}) {
            const auto frame=renderer.render(scene,{960,540},p*8*.8,s,p).copy();
            frame.save(QString("artifacts/birth-%1.png").arg(index++));
            if(p>0)QVERIFY(frame!=black);
        }
        const auto final=renderer.render(scene,{960,540},6.4,s,1).copy();
        QCOMPARE(final,renderer.render(scene,{960,540},6.4,s));
        QVERIFY(final!=renderer.render(scene,{960,540},7,s));
        QCOMPARE(birthProgress(-1,8),0.);QCOMPARE(birthProgress(4,8),.5);QCOMPARE(birthProgress(20,8),1.);
    }
    void birthOncePerLogin() {
        QTemporaryDir runtime;QVERIFY(runtime.isValid());
        BirthSession monitorOne(runtime.path(),"login-1"),monitorTwo(runtime.path(),"login-1");
        QCOMPARE(monitorOne.start(100000),100000.);
        QCOMPARE(monitorTwo.start(101000),100000.);
        BirthSession afterCrash(runtime.path(),"login-1");QCOMPARE(afterCrash.start(120000),100000.);
        QCOMPARE(afterCrash.start(120001,120000),120000.);
        BirthSession afterReplay(runtime.path(),"login-1");QCOMPARE(afterReplay.start(121000),120000.);
        BirthSession nextLogin(runtime.path(),"login-2");QCOMPARE(nextLogin.start(130000),130000.);
    }
    void birthPreviewPause() {
        Preview preview;preview.resize(960,540);Settings s;s.scene=1;s.palette=1;s.characterSize=9;
        preview.setSettings(s);preview.replayBirth();QTest::qWait(120);preview.setPaused(true);preview.tick();
        const auto frozen=preview.frame().copy();QTest::qWait(100);preview.tick();QCOMPARE(preview.frame(),frozen);
        preview.setPaused(false);QTest::qWait(160);preview.tick();QVERIFY(preview.frame()!=frozen);
    }
    void nativeBirthStartsBlack() {
        const auto oldRuntime=qgetenv("XDG_RUNTIME_DIR"),oldSession=qgetenv("XDG_SESSION_ID");
        const auto runtime=config_.path()+"/runtime";QDir().mkpath(runtime);
        QFile::setPermissions(runtime,QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner);
        qputenv("XDG_RUNTIME_DIR",runtime.toUtf8());qputenv("XDG_SESSION_ID","test-birth");
        auto cleanup=qScopeGuard([&]{qputenv("XDG_RUNTIME_DIR",oldRuntime);qputenv("XDG_SESSION_ID",oldSession);});
        QQmlEngine engine;QQmlComponent component(&engine);
        const auto module=QUrl::fromLocalFile(QString(PLASMA_PACKAGE_PATH)+"/contents/ui/AsciiGenesis").toString();
        component.setData(("import QtQuick\nimport \""+module+"\" as Ascii\nAscii.GenesisView { width:640; height:360; sceneIndex:1; birthDuration:0.2 }").toUtf8(),QUrl());
        QVERIFY2(component.isReady(),qPrintable(component.errorString()));
        std::unique_ptr<QObject> object(component.create());QVERIFY(object);
        auto* item=qobject_cast<QQuickPaintedItem*>(object.get());QVERIFY(item);
        QImage first(640,360,QImage::Format_RGB32);{QPainter p(&first);item->paint(&p);}
        for(int y=0;y<first.height();++y)for(int x=0;x<first.width();++x)QCOMPARE(first.pixelColor(x,y),QColor(Qt::black));
        QTest::qWait(300);
        QImage final(640,360,QImage::Format_RGB32);{QPainter p(&final);item->paint(&p);}
        QVERIFY(final!=first);
    }
    void artifactsAndBenchmark() {
        QSettings().clear();
        QDir().mkpath("artifacts");BlackHole scene;GridRenderer renderer;Settings settings;
        { Window w;w.show();
          for(QSize size:{QSize(820,700),QSize(1180,760)}) {
              w.resize(size);QTest::qWait(80);
              w.grab().save(QString("artifacts/window-%1.png").arg(size.width()));
          }
        }
        for(int palette:{0,1}) {
            settings.palette=palette;
            for(int frame=0;frame<4;++frame)
                renderer.render(scene,{1200,700},frame*.5,settings).save(QString("artifacts/scene-%1-%2.png").arg(palette).arg(frame));
        }
        settings.palette=0;
        for(QSize size:{QSize(640,360),QSize(1200,720),QSize(1920,1080)}) {
            QElapsedTimer clock;clock.start();
            for(int i=0;i<60;++i) renderer.render(scene,size,i/30.,settings);
            qInfo()<<size<<"mean generation + raster ms:"<<clock.nsecsElapsed()/1e6/60;
        }
        QSettings().clear();
    }
};
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    if(app.arguments().size()==3 && app.arguments()[1]=="--settings-probe") {
        app.setOrganizationName("AsciiWallpapersTests");app.setApplicationName("tests");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,app.arguments()[2]);
        const auto s=Settings::load();
        return s.characterSize==18 && s.speed==.7 && s.brightness==1.4 && s.palette==1 && s.fps==45 && s.scene==1 ? 0 : 1;
    }
    Tests tests;return QTest::qExec(&tests,argc,argv);
}
#include "tests.moc"
