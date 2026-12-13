#include "window.h"
#include "build_config.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QLockFile>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>
#include <csignal>
#include <memory>
#include <string_view>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusObjectPath>

namespace {
volatile std::sig_atomic_t interrupted=0; void onSignal(int) { interrupted=1; }
bool graphicalSessionActive() {
    QDBusInterface manager("org.freedesktop.systemd1","/org/freedesktop/systemd1","org.freedesktop.systemd1.Manager");
    QDBusReply<QDBusObjectPath> path=manager.call("GetUnit","graphical-session.target");
    if(!path.isValid())return true;
    QDBusInterface unit("org.freedesktop.systemd1",path.value().path(),"org.freedesktop.systemd1.Unit");
    return unit.property("ActiveState").toString()=="active";
}
}
int main(int argc,char** argv) {
    bool serviceMode=false,replayMode=false;
    for(int i=1;i<argc;++i){if(std::string_view(argv[i])=="--service")serviceMode=true;if(std::string_view(argv[i])=="--replay-birth")replayMode=true;}
    std::unique_ptr<QCoreApplication> application;
    bool coreMode=serviceMode || replayMode;
    for(int i=1;i<argc;++i)if(std::string_view(argv[i])=="--restore-desktop"||std::string_view(argv[i])=="--installation-info"||std::string_view(argv[i])=="--version")coreMode=true;
    if(coreMode)application=std::make_unique<QCoreApplication>(argc,argv);
    else application=std::make_unique<QApplication>(argc,argv);
    auto& app=*application;
    QCoreApplication::setOrganizationName("AsciiWallpapers");
    QCoreApplication::setApplicationName("ascii-wallpapers");
    QCoreApplication::setApplicationVersion(ascii::appVersion);
    QCommandLineParser parser; parser.setApplicationDescription("Wallpapers procedurais em ASCII");parser.addHelpOption();parser.addVersionOption();
    parser.addOption({"restore-desktop","Restaura o wallpaper salvo após uma interrupção inesperada."});
    parser.addOption({"desktop-test","Aplica por 12 segundos, confirma o plugin e restaura o desktop."});
    parser.addOption({"capture","Salva uma captura da prévia e encerra após 3 segundos.","path"});
    parser.addOption({"apply","Abre a interface e aplica o wallpaper automaticamente."});
    parser.addOption({"art","Seleciona a arte do anexo animada, em âmbar, com caracteres de 9 px."});
    parser.addOption({"service","Aplica as preferências salvas em segundo plano, sem abrir janela."});
    parser.addOption({"replay-birth","Repete o nascimento no wallpaper ativo, sem reiniciar a sessão."});
    parser.addOption({"birth-preview","Mostra a formação inicial na prévia."});
    parser.addOption({"installation-info","Mostra versão e ID do plugin em JSON."});
    parser.addOption({"forget-missing","Descarta explicitamente áreas ausentes durante a restauração."});
    parser.process(app);
    if(parser.isSet("installation-info")){QTextStream(stdout)<<QJsonDocument(QJsonObject{{"version",ascii::appVersion},{"pluginId",ascii::DesktopBackend::pluginId()}}).toJson(QJsonDocument::Compact)<<Qt::endl;return 0;}
    if(replayMode) {
        ascii::DesktopBackend backend;const auto error=backend.replayBirth();
        if(!error.isEmpty())QTextStream(stderr)<<error<<Qt::endl;
        return error.isEmpty()?0:1;
    }
    if(serviceMode && (parser.isSet("capture") || parser.isSet("desktop-test"))) {
        QTextStream(stderr)<<"--service não pode ser combinado com --capture ou --desktop-test.\n";return 1;
    }
    const auto directory=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation); QDir().mkpath(directory);
    QLockFile lock(directory+"/session.lock"); lock.setStaleLockTime(0);
    if(!lock.tryLock()) { QTextStream(stderr)<<"Uma instância já está em execução. Feche o app ou pare ascii-wallpapers.service.\n"; return 1; }
    if(parser.isSet("art")) {
        auto s=ascii::Settings::load();s.sceneId="black-hole-art";s.palette=1;s.characterSize=9;s.brightness=1.3;s.speed=.8;s.fps=30;s.save();
    }
    ascii::DesktopBackend recovery;
    if(parser.isSet("restore-desktop")) { const auto error=recovery.restore(parser.isSet("forget-missing"));if(!error.isEmpty())QTextStream(stderr)<<error<<Qt::endl;return error.isEmpty()?0:1; }
    const auto error=serviceMode ? recovery.resume() : recovery.restore();
    if(!error.isEmpty()) {
        QTextStream(stderr)<<error<<Qt::endl;
        if(serviceMode)return 1;
    }
    if(serviceMode) {
        const auto result=recovery.apply(ascii::Settings::load());
        if(!result.isEmpty()) { QTextStream(stderr)<<result<<Qt::endl;return 1; }
        QTextStream(stdout)<<"Wallpaper aplicado. Serviço ativo sem janela; SIGTERM restaura o desktop."<<Qt::endl;
    } else if(parser.isSet("desktop-test")) {
        const auto result=recovery.apply(ascii::Settings::load());
        if(!result.isEmpty()) { qCritical().noquote()<<result;return 1; }
        qInfo()<<"Plugin aplicado; restauração em 12 segundos.";
        QTimer::singleShot(12000,&app,[&]{const auto result=recovery.stop();qInfo().noquote()<<(result.isEmpty()?"PASS: desktop restaurado":result);app.exit(result.isEmpty()?0:1);});
    } else {
        auto* window=new ascii::Window; window->setAttribute(Qt::WA_DeleteOnClose); window->show();
        if(parser.isSet("birth-preview"))window->preview()->replayBirth();
        if(parser.isSet("apply"))QTimer::singleShot(500,window,[window]{window->applyWallpaper();});
        if(parser.isSet("capture")) QTimer::singleShot(3000,&app,[&,window]{
            const auto path=parser.value("capture");
            QDir().mkpath(QFileInfo(path).absolutePath());
            const bool saved=window->grab().save(path);
            if(!saved) qCritical()<<"Falha ao salvar captura:"<<path;
            qInfo()<<"Render CPU (ms):"<<window->preview()->frameMs()<<"Grid:"<<window->preview()->grid().columns<<window->preview()->grid().rows;
            window->close();
            if(!saved)app.exit(1);
        });
    }
    std::signal(SIGINT,onSignal);std::signal(SIGTERM,onSignal);
    QTimer signalTimer; QObject::connect(&signalTimer,&QTimer::timeout,&app,[&]{if(interrupted)app.quit();});signalTimer.start(100);
    const int result=app.exec();
    if(serviceMode) {
        if(!graphicalSessionActive()) {
            recovery.keepForNextLogin();
            QTextStream(stdout)<<"Fim da sessão: wallpaper mantido para iniciar preto no próximo login."<<Qt::endl;
            return result;
        }
        const auto error=recovery.stop();
        if(!error.isEmpty()){QTextStream(stderr)<<error<<Qt::endl;return 1;}
        QTextStream(stdout)<<"Serviço encerrado; configuração anterior do desktop restaurada."<<Qt::endl;
    }
    return result;
}
