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

// Explicit opt-in integration test; never run by CTest.
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    app.setOrganizationName("AsciiWallpapers");app.setApplicationName("ascii-wallpapers");
    const auto directory=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);QDir().mkpath(directory);
    QLockFile lock(directory+"/session.lock");lock.setStaleLockTime(0);
    QTextStream out(stdout);
    if(!lock.tryLock()) {out<<"FAIL: feche o aplicativo antes de testar\n";return 1;}
    ascii::DesktopBackend backend;
    ascii::Settings art;art.scene=1;art.palette=1;art.characterSize=9;art.brightness=1.3;
    auto error=backend.restore();if(error.isEmpty())error=backend.apply(art);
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
