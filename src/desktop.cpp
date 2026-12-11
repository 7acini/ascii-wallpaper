#include "desktop.h"
#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QDateTime>
namespace ascii {
namespace {
QString journalPath() { return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)+"/desktop-restore.json"; }
QString quoted(const QString& s) { return QString::fromUtf8(QJsonDocument(QJsonArray{s}).toJson(QJsonDocument::Compact)).mid(1).chopped(1); }
}
DesktopBackend::~DesktopBackend() { if(active()) stop(); }
QString DesktopBackend::environment() const {
    return qEnvironmentVariable("XDG_CURRENT_DESKTOP", "desconhecido")+" / "+qEnvironmentVariable("XDG_SESSION_TYPE", "desconhecida");
}
QString DesktopBackend::script(const QString& code, bool* ok) const {
    QDBusInterface plasma("org.kde.plasmashell","/PlasmaShell","org.kde.PlasmaShell");
    plasma.setTimeout(5000);
    QDBusReply<QString> reply=plasma.call("evaluateScript",code);
    if(ok) *ok=reply.isValid();
    return reply.isValid() ? reply.value() : reply.error().message();
}
bool DesktopBackend::supported() const {
    if (!qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains("KDE",Qt::CaseInsensitive)) return false;
    QDBusInterface plasma("org.kde.plasmashell","/PlasmaShell","org.kde.PlasmaShell");
    return plasma.isValid();
}
bool DesktopBackend::writeJournal() const {
    QDir().mkpath(QFileInfo(journalPath()).absolutePath());
    QSaveFile f(journalPath());
    if(!f.open(QIODevice::WriteOnly)) return false;
    f.write(QJsonDocument(previous_).toJson()); return f.commit();
}
QString DesktopBackend::configScript(const Settings& s) const {
    return QString("d.currentConfigGroup=['Wallpaper',%1,'General'];"
        "d.writeConfig('CharacterSize',%2);d.writeConfig('Speed',%3);d.writeConfig('Brightness',%4);"
        "d.writeConfig('Palette',%5);d.writeConfig('Fps',%6);d.writeConfig('Scene',%7);d.writeConfig('BirthDuration',%8);")
        .arg(quoted(pluginId())).arg(s.characterSize).arg(s.speed).arg(s.brightness).arg(s.palette).arg(s.fps).arg(s.scene).arg(s.birthDuration);
}
QString DesktopBackend::apply(const Settings& settings) {
    if(active()) return update(settings);
    if(!supported()) return "Aplicação indisponível nesta sessão ("+environment()+"). O MVP usa o plugin nativo do KDE Plasma 6. A prévia continua disponível.";
    const auto installed=QStandardPaths::locate(QStandardPaths::GenericDataLocation,"plasma/wallpapers/"+pluginId()+"/metadata.json");
    if(installed.isEmpty()) return "Instale o plugin do Plasma com o comando do README e reabra o aplicativo. A prévia já está disponível.";
    if(QFile::exists(journalPath())) {
        const auto error=restore(); if(!error.isEmpty()) return error;
    }
    bool ok=false;
    const auto json=script("print(JSON.stringify(desktops().map(d=>({id:d.id,plugin:d.wallpaperPlugin}))))",&ok);
    if(!ok) return "Falha ao consultar o Plasma: "+json;
    const auto doc=QJsonDocument::fromJson(json.toUtf8());
    if(!doc.isArray() || doc.array().isEmpty()) return "O Plasma não retornou áreas de trabalho verificáveis.";
    previous_=doc.array();
    for(const auto& entry:previous_) if(entry.toObject()["plugin"].toString()==pluginId()) {
        previous_=QJsonArray(); return "Um wallpaper ASCII já está ativo. Interrompa a outra instância ou restaure o desktop antes de aplicar.";
    }
    if(!writeJournal()) { previous_=QJsonArray(); return "Não foi possível salvar a configuração anterior; nada foi aplicado."; }
    const auto result=script("for(const d of desktops()){ "+configScript(settings)+"d.wallpaperPlugin="+quoted(pluginId())+";}",&ok);
    if(!ok) { stop(); return "Falha ao aplicar: "+result; }
    const auto check=script("print(JSON.stringify(desktops().map(d=>d.wallpaperPlugin)))",&ok);
    if(!ok || !check.contains(pluginId())) { stop(); return "O Plasma não confirmou o plugin de wallpaper."; }
    return {};
}
QString DesktopBackend::update(const Settings& settings) {
    if(!active()) return {};
    bool ok;
    const auto result=script("for(const d of desktops()){if(d.wallpaperPlugin==="+quoted(pluginId())+"){"+configScript(settings)+"d.reloadConfig();}}",&ok);
    return ok ? QString{} : "Falha ao atualizar wallpaper: "+result;
}
QString DesktopBackend::stop() {
    if(!active()) return {};
    const QString data=QString::fromUtf8(QJsonDocument(previous_).toJson(QJsonDocument::Compact));
    bool ok;
    // Do not overwrite a wallpaper the user changed while this app was active.
    const auto result=script("const saved="+data+"; for(const s of saved){const d=desktopById(s.id);"
        "if(d && d.wallpaperPlugin==="+quoted(pluginId())+")d.wallpaperPlugin=s.plugin;}",&ok);
    if(!ok) return "Não foi possível restaurar o desktop: "+result+". Use --restore-desktop ao reabrir.";
    previous_=QJsonArray(); QFile::remove(journalPath()); return {};
}
QString DesktopBackend::restore() {
    if(!QFile::exists(journalPath())) return {};
    QFile f(journalPath());
    if(!f.open(QIODevice::ReadOnly)) return "Não foi possível ler o registro de restauração.";
    const auto doc=QJsonDocument::fromJson(f.readAll());
    if(!doc.isArray() || doc.array().isEmpty()) return "Registro de restauração inválido: "+journalPath();
    previous_=doc.array(); return stop();
}
QString DesktopBackend::resume() {
    if(!QFile::exists(journalPath()))return {};
    QFile f(journalPath());
    if(!f.open(QIODevice::ReadOnly))return "Não foi possível ler o registro de restauração.";
    const auto saved=QJsonDocument::fromJson(f.readAll());
    bool ok=false;
    const auto state=script("print(desktops().length>0 && desktops().every(d=>d.wallpaperPlugin==="+quoted(pluginId())+"))",&ok);
    if(ok && state.trimmed()=="true" && saved.isArray() && !saved.array().isEmpty()) {previous_=saved.array();return {};}
    return restore();
}
QString DesktopBackend::replayBirth() {
    bool ok=false;
    const auto result=script("let count=0;for(const d of desktops()){if(d.wallpaperPlugin==="+quoted(pluginId())+"){d.currentConfigGroup=['Wallpaper',"+quoted(pluginId())+",'General'];d.writeConfig('BirthReplay',"+QString::number(QDateTime::currentMSecsSinceEpoch())+");d.reloadConfig();count++;}}print(count)",&ok);
    return ok && result.trimmed().toInt()>0 ? QString{} : "O wallpaper com nascimento não está ativo: "+result;
}
}
