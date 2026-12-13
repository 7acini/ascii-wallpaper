#include "scene.h"
#include "renderer.h"
#include "settings.h"
#include "window.h"
#include "art_scene.h"
#include "scene_registry.h"
#include "preset.h"
#include "splash_gate.h"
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
class FakeDesktop : public DesktopTransport {
public:
    QMap<int,QString> plugins{{1,"org.kde.image"},{2,"org.kde.slideshow"}};
    QSet<int> blockedApply,blockedRestore;
    bool readError=false,failReadAfterRestore=false;
    int restoreCalls=0;
    bool available()const override{return true;}
    DesktopSnapshot snapshot()override{return readError?DesktopSnapshot{{},"controlled read failure"}:DesktopSnapshot{plugins,{}};}
    QString apply(const QSet<int>& ids,const Settings&,const QString& plugin,bool set)override{
        if(set)for(int id:ids)if(!blockedApply.contains(id)&&plugins.contains(id))plugins[id]=plugin;
        return {};
    }
    QString restore(const QList<RestoreEntry>& entries)override{
        ++restoreCalls;for(const auto& e:entries)if(!blockedRestore.contains(e.id)&&plugins.value(e.id)==e.applied)plugins[e.id]=e.previous;
        if(failReadAfterRestore)readError=true;
        return {};
    }
    QString replay(const QSet<int>&,const QString&)override{return {};}
};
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
          w.findChild<QComboBox*>("scene")->setCurrentIndex(0);
          w.findChild<QSpinBox*>("fps")->setValue(45); }
        { Window w;
          QCOMPARE(w.findChild<QSpinBox*>("characters")->value(),18);
          QCOMPARE(w.findChild<QDoubleSpinBox*>("speed")->value(),.7);
          QCOMPARE(w.findChild<QDoubleSpinBox*>("brightness")->value(),1.4);
          QCOMPARE(w.findChild<QComboBox*>("palette")->currentIndex(),1);
          QCOMPARE(w.findChild<QComboBox*>("scene")->currentIndex(),0);
          QCOMPARE(w.findChild<QSpinBox*>("fps")->value(),45); }
        QProcess child;
        child.start(QCoreApplication::applicationFilePath(),{"--settings-probe",config_.path()});
        QVERIFY(child.waitForFinished(5000));
        QCOMPARE(child.exitStatus(),QProcess::NormalExit);
        QCOMPARE(child.exitCode(),0);
    }
    void nativePlugin() {
        QQmlEngine engine;QQmlComponent component(&engine);
        const auto module=QUrl::fromLocalFile(QString(PLASMA_PACKAGE_PATH)+"/contents/ui/AsciiWallpaper_"+QString(appVersion).replace('.','_')).toString();
        component.setData(("import QtQuick\nimport \""+module+"\" as Ascii\nAscii.GenesisView { width:800; height:480; speed:0; sceneIndex:1 }").toUtf8(),QUrl());
        QVERIFY2(component.isReady(),qPrintable(component.errorString()));
        std::unique_ptr<QObject> object(component.create());QVERIFY(object);
        QCoreApplication::processEvents();
        auto* item=qobject_cast<QQuickPaintedItem*>(object.get());QVERIFY(item);
        QImage first(800,480,QImage::Format_RGB32);{QPainter p(&first);item->paint(&p);}
        QTest::qWait(90);
        QImage frozen(800,480,QImage::Format_RGB32);{QPainter p(&frozen);item->paint(&p);}
        QCOMPARE(first,frozen);
        QVERIFY(item->setProperty("speed",2.0));QTest::qWait(200);
        QImage moving(800,480,QImage::Format_RGB32);{QPainter p(&moving);item->paint(&p);}
        QVERIFY(first!=moving);
        QVERIFY(item->setProperty("colorPreset",1));QCoreApplication::processEvents();
        QImage amber(800,480,QImage::Format_RGB32);{QPainter p(&amber);item->paint(&p);}
        QVERIFY(moving!=amber);
    }
    void animatedArt() {
        ArtBlackHole scene;QVERIFY(scene.valid());GridRenderer renderer;Settings s;s.sceneId="black-hole";s.characterSize=9;s.brightness=1.3;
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
        Preview p;p.resize(960,540);s.speed=0;p.setSettings(s);p.tick();const auto frame=p.frame().copy();QTest::qWait(100);p.tick();QCOMPARE(p.frame(),frame);
        s.speed=1;p.setSettings(s);QTest::qWait(180);p.tick();QVERIFY(p.frame()!=frame);
        s.palette=1;QElapsedTimer clock;clock.start();
        for(int i=0;i<60;++i)renderer.render(scene,{1920,1080},i/30.,s);
        qInfo()<<"Art 1920x1080 mean generation + raster ms:"<<clock.nsecsElapsed()/1e6/60;
    }
    void birthFormation() {
        Settings s;s.sceneId="black-hole";s.palette=1;s.characterSize=9;s.brightness=1.3;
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
    void birthClockPauseAndReplay() {
        QTemporaryDir runtime;BirthSession clock(runtime.path(),"paused-login");
        QCOMPARE(clock.elapsed(100000,false),0.);
        QCOMPARE(clock.elapsed(101000,true),1.);
        QCOMPARE(clock.elapsed(110000,true),1.);
        QCOMPARE(clock.elapsed(110000,false),1.);
        QCOMPARE(clock.elapsed(111000,false),2.);
        QCOMPARE(clock.elapsed(112000,false,112000),0.);
        QCOMPARE(clock.elapsed(113000,false),1.);
    }
    void birthPreviewPause() {
        Preview preview;preview.resize(960,540);Settings s;s.sceneId="black-hole";s.palette=1;s.characterSize=9;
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
        const auto module=QUrl::fromLocalFile(QString(PLASMA_PACKAGE_PATH)+"/contents/ui/AsciiWallpaper_"+QString(appVersion).replace('.','_')).toString();
        component.setData(("import QtQuick\nimport \""+module+"\" as Ascii\nAscii.GenesisView { width:640; height:360; sceneIndex:1; birthDuration:0.2 }").toUtf8(),QUrl());
        QVERIFY2(component.isReady(),qPrintable(component.errorString()));
        std::unique_ptr<QObject> object(component.create());QVERIFY(object);
        QCoreApplication::processEvents();
        auto* item=qobject_cast<QQuickPaintedItem*>(object.get());QVERIFY(item);
        QImage first(640,360,QImage::Format_RGB32);{QPainter p(&first);item->paint(&p);}
        for(int y=0;y<first.height();++y)for(int x=0;x<first.width();++x)QCOMPARE(first.pixelColor(x,y),QColor(Qt::black));
        QTest::qWait(300);
        QImage final(640,360,QImage::Format_RGB32);{QPainter p(&final);item->paint(&p);}
        QVERIFY(final!=first);
        // Recreated component and an additional surface reuse the session epoch.
        std::unique_ptr<QObject> recreated(component.create());
        std::unique_ptr<QObject> additional(component.create());
        QTest::qWait(80);
        for(auto* value:{recreated.get(),additional.get()}){
            auto* next=qobject_cast<QQuickPaintedItem*>(value);QVERIFY(next);
            QImage current(640,360,QImage::Format_RGB32);{QPainter p(&current);next->paint(&p);}
            QVERIFY(current!=first);
        }
    }
    void pauseStopsGeneration() {
        Preview preview;preview.resize(960,540);Settings s;s.sceneId="aurora";s.speed=0;
        preview.setSettings(s);preview.tick();const auto initial=preview.generationCount();const auto phase=preview.seconds();
        QVERIFY(!preview.timerActive());QTest::qWait(160);preview.tick();QCOMPARE(preview.generationCount(),initial);
        s.palette=2;preview.setSettings(s);preview.tick();QCOMPARE(preview.generationCount(),initial+1);
        QTest::qWait(120);QCOMPARE(preview.generationCount(),initial+1);
        preview.show();QTest::qWait(40);auto before=preview.generationCount();preview.resize(800,500);QTest::qWait(40);
        QCOMPARE(preview.generationCount(),before+1);QVERIFY(!preview.timerActive());
        QCOMPARE(preview.seconds(),phase);s.speed=1;preview.setSettings(s);QTest::qWait(90);
        QVERIFY(preview.generationCount()>before+1);QVERIFY(preview.seconds()-phase<.2);QVERIFY(preview.timerActive());
    }
    void nativePauseAndAurora() {
        QQmlEngine engine;QQmlComponent component(&engine);
        const auto module=QUrl::fromLocalFile(QString(PLASMA_PACKAGE_PATH)+"/contents/ui/AsciiWallpaper_"+QString(appVersion).replace('.','_')).toString();
        component.setData(("import QtQuick\nimport \""+module+"\" as Ascii\nAscii.GenesisView { width:640; height:360; speed:0; sceneId:\"aurora\"; colorPreset:2; birthDuration:8 }").toUtf8(),QUrl());
        QVERIFY2(component.isReady(),qPrintable(component.errorString()));
        std::unique_ptr<QObject> object(component.create());QVERIFY(object);QCoreApplication::processEvents();
        auto count=[&]{return object->property("generationCount").toULongLong();};
        auto* view=qobject_cast<QQuickPaintedItem*>(object.get());QVERIFY(view);QVERIFY(count()>0);
        const auto first=count();QTest::qWait(160);QCOMPARE(count(),first);QVERIFY(!object->property("timerActive").toBool());
        QImage frame(640,360,QImage::Format_RGB32);{QPainter p(&frame);for(int i=0;i<5;++i)view->paint(&p);}QCOMPARE(count(),first);
        QVERIFY(object->setProperty("brightness",1.7));QTest::qWait(30);QCOMPARE(count(),first+1);
        view->setWidth(800);QTest::qWait(30);QCOMPARE(count(),first+2);
        object->setProperty("fps",60);QTest::qWait(40);QCOMPARE(count(),first+2);
        object->setProperty("speed",1.);QTest::qWait(100);QVERIFY(count()>first+2);
        QVERIFY(object->property("orbitSeconds").toDouble()<.25);
    }
    void auroraComposition() {
        Settings s;s.sceneId="aurora";s.characterSize=9;GridRenderer renderer;
        for(auto size:{QSize(480,300),QSize(1920,1080)})for(int palette:{0,2}){
            s.palette=palette;auto first=renderer.render(sceneFor(s.sceneId),size,0,s,0).copy();
            auto next=renderer.render(sceneFor(s.sceneId),size,.35,s).copy();QVERIFY(first!=next);
            int lit=0;for(const auto& cell:renderer.grid().cells){QVERIFY(cell.glyph>=32&&cell.glyph<=126);lit+=cell.glyph!=' ';}
            QVERIFY(lit>50);next.save(QString("artifacts/aurora-%1-%2.png").arg(size.width()).arg(palette));
        }
        QVERIFY(!sceneInfo("aurora").birth);QVERIFY(sceneInfo("black-hole").birth);
    }
    void sceneMigration() {
        for(int legacy:{0,1}){
            QSettings q;q.clear();q.setValue("scene",legacy);q.sync();
            auto settings=Settings::load();QCOMPARE(settings.sceneId,sceneIdFromLegacy(legacy));settings.save();
            QCOMPARE(QSettings().value("sceneId").toString(),settings.sceneId);
        }
        QSettings q;q.setValue("scene",1);q.setValue("sceneId","aurora");q.sync();QCOMPARE(Settings::load().sceneId,QString("aurora"));
        q.clear();QCOMPARE(Settings::load().sceneId,QString("black-hole"));
        q.setValue("sceneId","black-hole-art");q.sync();
        auto migrated=Settings::load();QCOMPARE(migrated.sceneId,QString("black-hole"));
        migrated.save();QCOMPARE(QSettings().value("sceneId").toString(),QString("black-hole"));
        QCOMPARE(scenes().size(),size_t(2));QCOMPARE(sceneInfo("black-hole").name,QString("Black Hole"));
        QCOMPARE(&sceneFor("black-hole"),&sceneFor("black-hole-art"));
        QCOMPARE(legacyIndex("black-hole"),1);
    }
    void plasmaConfigurationMigration() {
        const auto mainPath=QString(PLASMA_PACKAGE_PATH)+"/contents/ui/main.qml";
        QFile file(mainPath);QVERIFY(file.open(QIODevice::ReadOnly));const auto source=QString::fromUtf8(file.readAll());
        for(const auto& stable:{QString{},QString("aurora"),QString("black-hole-art")})for(int legacy:{0,1}) {
            auto code=source;code.remove("import org.kde.plasma.plasmoid\n");
            code.replace("WallpaperItem {",QString("Item { property var configuration: ({CharacterSize:9,Speed:0,Brightness:1,Palette:0,Fps:30,Scene:%1,SceneId:'%2',BirthDuration:0,BirthReplay:0})").arg(legacy).arg(stable));
            QQmlEngine engine;QQmlComponent component(&engine);component.setData(code.toUtf8(),QUrl::fromLocalFile(mainPath));
            QVERIFY2(component.isReady(),qPrintable(component.errorString()));
            std::unique_ptr<QObject> root(component.create());QVERIFY(root);
            const auto* view=root->findChild<QQuickPaintedItem*>();QVERIFY(view);
            QCOMPARE(view->property("sceneId").toString(),stable.isEmpty()?sceneIdFromLegacy(legacy):sceneInfo(stable).id);
        }
    }
    void presetsRoundtripAndReject() {
        Settings original;original.sceneId="aurora";original.palette=2;original.speed=.4;original.characterSize=17;
        auto document=exportPreset(original);Settings loaded;QString error;
        QVERIFY(importPreset(document,loaded,error));QCOMPARE(exportPreset(loaded),document);
        for(auto field:{"version","scene","palette","fps","brightness","format"}){
            auto invalid=document;
            if(QString(field)=="version")invalid[field]=99;
            else if(QString(field)=="fps")invalid[field]=1e100;
            else if(QString(field)=="brightness")invalid[field]=QString("bright");
            else invalid[field]=QString("unknown");
            Settings unchanged=original;QVERIFY(!importPreset(invalid,unchanged,error));QVERIFY(!error.isEmpty());QCOMPARE(exportPreset(unchanged),document);
        }
        auto oldPreset=exportPreset(Settings{});oldPreset["scene"]="black-hole-art";
        Settings migratedPreset;QVERIFY(importPreset(oldPreset,migratedPreset,error));
        QCOMPARE(migratedPreset.sceneId,QString("black-hole"));
        QCOMPARE(exportPreset(migratedPreset)["scene"].toString(),QString("black-hole"));
        const auto path=config_.path()+"/preset.json";QVERIFY(writePreset(path,original,error));QVERIFY(readPreset(path,loaded,error));QCOMPARE(exportPreset(loaded),document);
        Window w;QVERIFY(w.importFrom(path));QCOMPARE(w.findChild<QComboBox*>("scene")->currentData().toString(),QString("aurora"));
        QCOMPARE(Settings::load().sceneId,QString("aurora"));QVERIFY(!w.findChild<QPushButton*>("birth")->isEnabled());
        const auto before=exportPreset(Settings::load());QFile bad(path);QVERIFY(bad.open(QIODevice::WriteOnly));bad.write("not JSON");bad.close();
        QVERIFY(!w.importFrom(path));QCOMPARE(exportPreset(Settings::load()),before);
    }
    void splashFallbacks() {
        SplashGate absent(nullptr,[](SplashGate::Reply reply){reply(false,true);},100,5);absent.start();QVERIFY(absent.ready());
        SplashGate timeout(nullptr,[](SplashGate::Reply){},20,5);timeout.start();QTRY_VERIFY(timeout.ready());
        int queries=0;SplashGate finishing(nullptr,[&](SplashGate::Reply reply){reply(++queries<3,false);},200,5);
        finishing.start();QTRY_VERIFY(finishing.ready());QCOMPARE(queries,3);
    }
    void desktopPartialRecovery() {
        auto fake=std::make_shared<FakeDesktop>();const auto journal=config_.path()+"/partial.json";DesktopBackend backend(fake,journal);
        fake->blockedApply={2};fake->blockedRestore={1};QVERIFY(!backend.apply(Settings{}).isEmpty());
        QCOMPARE(backend.pendingIds(),QSet<int>{1});QVERIFY(QFile::exists(journal));QCOMPARE(fake->plugins[2],QString("org.kde.slideshow"));
        fake->blockedRestore.clear();QVERIFY(backend.restore().isEmpty());QCOMPARE(fake->plugins[1],QString("org.kde.image"));QVERIFY(!QFile::exists(journal));
    }
    void desktopManualMissingAndReadFailure() {
        auto fake=std::make_shared<FakeDesktop>();const auto journal=config_.path()+"/manual.json";DesktopBackend backend(fake,journal);
        QVERIFY(backend.apply(Settings{}).isEmpty());fake->plugins[1]="org.user.manual";fake->plugins.remove(2);
        QVERIFY(!backend.stop().isEmpty());QCOMPARE(fake->plugins[1],QString("org.user.manual"));QCOMPARE(backend.pendingIds(),QSet<int>{2});
        fake->plugins[2]=DesktopBackend::pluginId();fake->readError=true;QVERIFY(!backend.restore().isEmpty());QVERIFY(QFile::exists(journal));
        fake->readError=false;QVERIFY(backend.restore().isEmpty());QCOMPARE(fake->plugins[2],QString("org.kde.slideshow"));
    }
    void desktopLegacyAndUnconfirmedRestore() {
        auto fake=std::make_shared<FakeDesktop>();const auto journal=config_.path()+"/legacy.json";
        QFile f(journal);QVERIFY(f.open(QIODevice::WriteOnly));f.write("[{\"id\":1,\"plugin\":\"org.kde.image\"}]");f.close();
        fake->plugins[1]="org.ascii.blackhole.genesis";fake->blockedRestore={1};DesktopBackend backend(fake,journal);
        QVERIFY(!backend.restore().isEmpty());QVERIFY(QFile::exists(journal));fake->blockedRestore.clear();QVERIFY(backend.restore().isEmpty());
        QCOMPARE(fake->plugins[1],QString("org.kde.image"));QVERIFY(!QFile::exists(journal));
    }
    void desktopReadbackFailureAndEmptyRecord() {
        QTemporaryDir dir;const auto path=dir.filePath("restore.json");auto transport=std::make_shared<FakeDesktop>();
        DesktopBackend backend(transport,path);QVERIFY(backend.apply(Settings{}).isEmpty());
        transport->failReadAfterRestore=true;
        QVERIFY(!backend.stop().isEmpty());QVERIFY(QFile::exists(path));
        QCOMPARE(backend.pendingIds().size(),2);
        transport->readError=false;transport->failReadAfterRestore=false;
        QVERIFY(backend.stop().isEmpty());QVERIFY(!QFile::exists(path));
        QFile record(path);QVERIFY(record.open(QIODevice::WriteOnly));record.write("[]");record.close();
        QVERIFY(backend.restore().isEmpty());QVERIFY(!QFile::exists(path));
        QVERIFY(record.open(QIODevice::WriteOnly));record.write("not JSON");record.close();
        QVERIFY(!backend.restore().isEmpty());QVERIFY(QFile::exists(path));
    }
    void desktopNewAreaAndScopedApply() {
        auto fake=std::make_shared<FakeDesktop>();DesktopBackend backend(fake,config_.path()+"/scope.json");
        QVERIFY(backend.apply(Settings{},{1}).isEmpty());QCOMPARE(fake->plugins[2],QString("org.kde.slideshow"));
        fake->plugins[1]="org.user.manual";QVERIFY(backend.apply(Settings{}).isEmpty());
        QCOMPARE(fake->plugins[1],QString("org.user.manual"));QCOMPARE(fake->plugins[2],DesktopBackend::pluginId());
        QVERIFY(backend.stop().isEmpty());QCOMPARE(fake->plugins[1],QString("org.user.manual"));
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
        return s.characterSize==18 && s.speed==.7 && s.brightness==1.4 && s.palette==1 && s.fps==45 && s.sceneId=="black-hole" ? 0 : 1;
    }
    Tests tests;return QTest::qExec(&tests,argc,argv);
}
#include "tests.moc"
