#include "desktop.h"
#include <QApplication>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include <QtTest>
#include <QTextStream>
#include <QSettings>
#include <QLockFile>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <unistd.h>

// Explicit opt-in integration test; never run by CTest.
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    app.setOrganizationName("AsciiWallpapers");app.setApplicationName("ascii-wallpapers");
    const auto directory=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);QDir().mkpath(directory);
    QLockFile lock(directory+"/session.lock");lock.setStaleLockTime(0);
    QTextStream out(stdout);
    if(!lock.tryLock()) {out<<"FAIL: feche o aplicativo antes de testar\n";return 1;}
    ascii::DesktopBackend backend;
    ascii::Settings art;art.sceneId="black-hole-art";art.palette=1;art.characterSize=9;art.brightness=1.3;
    auto error=backend.restore();
    if(app.arguments().contains("--benchmark")) {
        QProcess find;find.start("pgrep",{"-x","plasmashell"});find.waitForFinished();
        const QString process=QString::fromUtf8(find.readAllStandardOutput()).trimmed();
        auto ticks=[&]()->qlonglong{QFile f("/proc/"+process+"/stat");if(!f.open(QIODevice::ReadOnly))return -1;const auto b=f.readAll();const auto fields=b.mid(b.lastIndexOf(')')+2).split(' ');return fields.value(11).toLongLong()+fields.value(12).toLongLong();};
        if(!error.isEmpty()||process.contains('\n')||ticks()<0){out<<"FAIL: "<<error<<Qt::endl;return 1;}
        // Explicit IDs from the user session, with physical outputs left connected.
        QSet<int> scope;
        for(const auto& argument:app.arguments())if(argument.startsWith("--desktop="))scope.insert(argument.mid(10).toInt());
        for(const auto& scene:{QString("black-hole-art"),QString("aurora")}) {
            art.sceneId=scene;art.birthDuration=0;art.speed=1;art.palette=scene=="aurora"?2:1;
            error=backend.apply(art,scope);if(!error.isEmpty())break;
            for(int pause=0;pause<2;++pause){
                art.speed=pause?0:1;error=backend.update(art);if(!error.isEmpty())break;
                QTest::qWait(1500);const auto before=ticks();QElapsedTimer timer;timer.start();QTest::qWait(4000);
                const double cpu=100.*(ticks()-before)/sysconf(_SC_CLK_TCK)/(timer.elapsed()/1000.);
                out<<scene<<" surfaces="<<backend.pendingIds().size()<<" paused="<<pause<<" plasmashell_cpu_percent="<<cpu<<Qt::endl;
            }
            const auto stopped=backend.stop();if(error.isEmpty())error=stopped;if(!error.isEmpty())break;
        }
        out<<"restoration="<<error<<Qt::endl;return error.isEmpty()?0:1;
    }
    if(error.isEmpty())error=backend.apply(art);
    if(!error.isEmpty()) {out<<"FAIL: "<<error<<Qt::endl;return 1;}
    out<<"Wallpaper aplicado: "<<backend.environment()<<Qt::endl;
    if(app.arguments().contains("--lifecycle-only")) {
        backend.keepForNextLogin();
        ascii::DesktopBackend nextLogin;
        error=nextLogin.resume();
        const bool adopted=nextLogin.active();
        if(error.isEmpty())error=nextLogin.replayBirth();
        if(error.isEmpty())error=nextLogin.stop();
        out<<"adopted="<<adopted<<" error="<<error<<Qt::endl;
        return adopted && error.isEmpty()?0:1;
    }
    QWidget probe;probe.setWindowTitle("ASCII · teste de interação normal");probe.resize(480,240);
    auto* layout=new QVBoxLayout(&probe);
    layout->addWidget(new QLabel("Janela comum sobre o wallpaper nativo do Plasma."));
    auto* button=new QPushButton("Testar clique e foco");layout->addWidget(button);
    int clicks=0;QObject::connect(button,&QPushButton::clicked,&probe,[&]{++clicks;});
    probe.show();probe.activateWindow();
    const bool focused=QTest::qWaitForWindowActive(&probe,5000);
    QTest::mouseClick(button,Qt::LeftButton);
    probe.resize(640,320);QTest::qWait(1000);
    probe.grab().save("artifacts/desktop-interaction.png");
    probe.showMinimized();QTest::qWait(1000);probe.showNormal();QTest::qWait(1000);
    ascii::Settings amber=art;amber.speed=2;
    const auto updateError=backend.update(amber);QTest::qWait(2000);
    amber.speed=0;const auto pauseError=backend.update(amber);QTest::qWait(1000);
    probe.close();
    // Simulate logout persistence without ending the user's graphical session.
    backend.keepForNextLogin();
    ascii::DesktopBackend nextLogin;
    error=nextLogin.resume();
    const bool adopted=nextLogin.active();
    if(error.isEmpty())error=nextLogin.stop();
    const bool passed=focused && clicks==1 && adopted && error.isEmpty() && updateError.isEmpty() && pauseError.isEmpty();
    out<<"Foco="<<focused<<" cliques="<<clicks<<" atualizar="<<updateError<<" pausar="<<pauseError<<" restaurar="<<error<<Qt::endl;
    out<<(passed?"PASS":"FAIL")<<Qt::endl;
    return passed?0:1;
}
