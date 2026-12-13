#include "desktop.h"
#include "scene_registry.h"
#include <QDBusConnection>
#include <QDBusMessage>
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
QString quoted(const QString& s){return QString::fromUtf8(QJsonDocument(QJsonArray{s}).toJson(QJsonDocument::Compact)).mid(1).chopped(1);}
QString idsJson(const QSet<int>& ids){QJsonArray a;for(int id:ids)a.append(id);return QString::fromUtf8(QJsonDocument(a).toJson(QJsonDocument::Compact));}
QString idList(const QSet<int>& ids){QStringList out;for(int id:ids)out<<QString::number(id);return out.join(", ");}
QString script(const QString& code,bool& ok){
    auto message=QDBusMessage::createMethodCall("org.kde.plasmashell","/PlasmaShell","org.kde.PlasmaShell","evaluateScript");message<<code;
    QDBusReply<QString> reply=QDBusConnection::sessionBus().call(message,QDBus::Block,5000);ok=reply.isValid();
    return ok?reply.value():reply.error().message();
}
class PlasmaTransport final:public DesktopTransport {
public:
    bool available()const override{return qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains("KDE",Qt::CaseInsensitive)&&QDBusConnection::sessionBus().isConnected();}
    DesktopSnapshot snapshot()override{
        bool ok=false;auto text=script("print(JSON.stringify(desktops().map(d=>({id:d.id,plugin:d.wallpaperPlugin}))))",ok);
        if(!ok)return {{},text};
        QJsonParseError parse;const auto doc=QJsonDocument::fromJson(text.toUtf8(),&parse);
        if(parse.error!=QJsonParseError::NoError||!doc.isArray())return {{},"Resposta inválida do Plasma."};
        DesktopSnapshot result;
        for(const auto& entry:doc.array()){
            const auto o=entry.toObject();const auto value=o["id"].toDouble(-1);const auto plugin=o["plugin"].toString();
            if(value<0||value>2147483647||value!=int(value)||plugin.isEmpty()||result.plugins.contains(int(value)))return {{},"Área de trabalho inválida ou duplicada."};
            result.plugins[int(value)]=plugin;
        }
        return result;
    }
    QString apply(const QSet<int>& ids,const Settings& s,const QString& plugin,bool setPlugin)override{
        auto settings=s;settings.sanitize();
        QString code="const ids="+idsJson(ids)+";for(const d of desktops()){if(!ids.includes(d.id))continue;";
        if(!setPlugin)code+="if(d.wallpaperPlugin!=="+quoted(plugin)+")continue;";
        code+="d.currentConfigGroup=['Wallpaper',"+quoted(plugin)+",'General'];";
        code+=QString("d.writeConfig('CharacterSize',%1);d.writeConfig('Speed',%2);d.writeConfig('Brightness',%3);d.writeConfig('Palette',%4);d.writeConfig('Fps',%5);d.writeConfig('Scene',%6);d.writeConfig('SceneId',%7);d.writeConfig('BirthDuration',%8);")
            .arg(settings.characterSize).arg(settings.speed).arg(settings.brightness).arg(settings.palette).arg(settings.fps).arg(legacyIndex(settings.sceneId)).arg(quoted(settings.sceneId)).arg(settings.birthDuration);
        if(setPlugin)code+="d.wallpaperPlugin="+quoted(plugin)+";";
        code+="d.reloadConfig();}";bool ok;const auto result=script(code,ok);return ok?QString{}:result;
    }
    QString restore(const QList<RestoreEntry>& entries)override{
        QJsonArray data;for(const auto& e:entries)data.append(QJsonObject{{"id",e.id},{"previous",e.previous},{"applied",e.applied}});
        const QString code="const saved="+QString::fromUtf8(QJsonDocument(data).toJson(QJsonDocument::Compact))+";for(const s of saved){const d=desktopById(s.id);if(d&&d.wallpaperPlugin===s.applied)d.wallpaperPlugin=s.previous;}";
        bool ok;const auto result=script(code,ok);return ok?QString{}:result;
    }
    QString replay(const QSet<int>& ids,const QString& plugin)override{
        const QString code="const ids="+idsJson(ids)+";for(const d of desktops()){if(ids.includes(d.id)&&d.wallpaperPlugin==="+quoted(plugin)+"){d.currentConfigGroup=['Wallpaper',"+quoted(plugin)+",'General'];d.writeConfig('BirthReplay',"+QString::number(QDateTime::currentMSecsSinceEpoch())+");d.reloadConfig();}}";
        bool ok;const auto result=script(code,ok);return ok?QString{}:result;
    }
};
}
DesktopBackend::DesktopBackend(std::shared_ptr<DesktopTransport> transport,QString journal):transport_(transport?std::move(transport):std::make_shared<PlasmaTransport>()),journal_(std::move(journal)){
    if(journal_.isEmpty())journal_=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)+"/desktop-restore.json";
}
DesktopBackend::~DesktopBackend(){if(active())stop();}
bool DesktopBackend::ownedPlugin(const QString& id){return id.startsWith("org.ascii.wallpapers.v")||id=="org.ascii.blackhole.genesis"||id=="org.ascii.blackhole.art"||id=="org.ascii.blackhole";}
QString DesktopBackend::environment()const{return qEnvironmentVariable("XDG_CURRENT_DESKTOP","desconhecido")+" / "+qEnvironmentVariable("XDG_SESSION_TYPE","desconhecida");}
bool DesktopBackend::supported()const{return transport_->available();}
QSet<int> DesktopBackend::pendingIds()const{QSet<int> ids;for(const auto& entry:previous_)ids.insert(entry.id);return ids;}
bool DesktopBackend::writeJournal()const{
    if(previous_.isEmpty())return !QFile::exists(journal_)||QFile::remove(journal_);
    QDir().mkpath(QFileInfo(journal_).absolutePath());QSaveFile file(journal_);if(!file.open(QIODevice::WriteOnly))return false;
    QJsonArray entries;for(const auto& e:previous_)entries.append(QJsonObject{{"id",e.id},{"previousPlugin",e.previous},{"appliedPlugin",e.applied}});
    const auto bytes=QJsonDocument(QJsonObject{{"schemaVersion",1},{"desktops",entries}}).toJson();return file.write(bytes)==bytes.size()&&file.commit();
}
QString DesktopBackend::loadJournal(){
    if(!QFile::exists(journal_))return {};
    QFile file(journal_);if(!file.open(QIODevice::ReadOnly))return "Não foi possível ler o registro de restauração.";
    QJsonParseError parse;auto doc=QJsonDocument::fromJson(file.readAll(),&parse);QJsonArray entries;
    const bool legacy=doc.isArray();
    if(parse.error!=QJsonParseError::NoError)return "Registro de restauração inválido: "+journal_;
    if(legacy)entries=doc.array();
    else if(doc.isObject()&&doc.object()["schemaVersion"].toInt()==1&&doc.object()["desktops"].isArray())entries=doc.object()["desktops"].toArray();
    else return "Versão de registro de restauração inválida: "+journal_;
    QList<RestoreEntry> loaded;QSet<int> ids;
    for(const auto& v:entries){
        const auto o=v.toObject();const auto value=o["id"].toDouble(-1);
        const QString before=o[legacy?"plugin":"previousPlugin"].toString(),applied=legacy?QString("org.ascii.blackhole.genesis"):o["appliedPlugin"].toString();
        if(value<0||value>2147483647||value!=int(value)||before.isEmpty()||!ownedPlugin(applied)||ids.contains(int(value)))return "Entrada inválida no registro: "+journal_;
        ids.insert(int(value));loaded.append({int(value),before,applied});
    }
    previous_=loaded;return {};
}
QString DesktopBackend::apply(const Settings& settings,QSet<int> scope){
    if(!supported())return "Aplicação indisponível nesta sessão ("+environment()+"). A prévia continua disponível; use KDE Plasma 6.";
    if(!active()&&QFile::exists(journal_)){const auto error=restore();if(!error.isEmpty())return error;}
    const auto before=transport_->snapshot();if(!before.valid())return before.error;
    if(scope.isEmpty())for(auto it=before.plugins.cbegin();it!=before.plugins.cend();++it)scope.insert(it.key());
    if(scope.isEmpty())return "O Plasma não retornou áreas de trabalho.";
    const auto known=pendingIds();QSet<int> created;
    for(int id:scope){
        if(known.contains(id))continue;
        if(!before.plugins.contains(id))return "Área indisponível: "+QString::number(id);
        if(before.plugins[id]==pluginId())return "Wallpaper ASCII ativo sem registro anterior na área "+QString::number(id)+". Selecione outro fundo antes de aplicar.";
        previous_.append({id,before.plugins[id],pluginId()});created.insert(id);
    }
    if(!writeJournal())return "Não foi possível salvar o registro; aplicação cancelada.";
    const auto result=transport_->apply(created,settings,pluginId(),true);
    if(created.isEmpty())return update(settings);
    const auto after=transport_->snapshot();QSet<int> failed;
    for(int id:created)if(!after.valid()||after.plugins.value(id)!=pluginId())failed.insert(id);
    if(!result.isEmpty()||!failed.isEmpty()){
        const auto recovery=stop();
        return "Aplicação incompleta nas áreas ["+idList(failed)+"]. "+result+" "+recovery;
    }
    return update(settings);
}
QString DesktopBackend::update(const Settings& settings){
    if(!active())return {};
    const auto state=transport_->snapshot();if(!state.valid())return state.error;
    QSet<int> ids;for(const auto& e:previous_)if(state.plugins.value(e.id)==e.applied&&e.applied==pluginId())ids.insert(e.id);
    if(ids.isEmpty())return "Nenhuma área registrada está usando este wallpaper.";
    const auto result=transport_->apply(ids,settings,pluginId(),false);
    const auto after=transport_->snapshot();if(!after.valid())return after.error;
    QSet<int> failed;for(int id:ids)if(after.plugins.value(id)!=pluginId())failed.insert(id);
    return !result.isEmpty()?result:failed.isEmpty()?QString{}:"Atualização incompleta: "+idList(failed);
}
QString DesktopBackend::stop(bool forgetMissing){
    if(!active())return {};
    const auto before=transport_->snapshot();if(!before.valid())return "Restauração pendente: "+before.error;
    QList<RestoreEntry> targets,pending;
    for(const auto& e:previous_){
        if(!before.plugins.contains(e.id)){if(!forgetMissing)pending.append(e);}
        else if(before.plugins[e.id]==e.applied)targets.append(e);
        // A different plugin is a manual change (or already restored): preserve it.
    }
    const auto result=targets.isEmpty()?QString{}:transport_->restore(targets);
    const auto after=transport_->snapshot();
    for(const auto& e:targets)if(!after.valid()||!after.plugins.contains(e.id)||after.plugins[e.id]==e.applied)pending.append(e);
    previous_=pending;
    if(!writeJournal())return "Não foi possível atualizar o registro de recuperação: "+journal_;
    if(!pending.isEmpty())return "Restauração pendente nas áreas ["+idList(pendingIds())+"]. Registro preservado: "+journal_+". "+result;
    return {};
}
QString DesktopBackend::restore(bool forgetMissing){
    const auto error=loadJournal();if(!error.isEmpty())return error;
    if(active())return stop(forgetMissing);
    if(supported()){
        const auto state=transport_->snapshot();if(!state.valid())return state.error;
        for(auto it=state.plugins.cbegin();it!=state.plugins.cend();++it)if(ownedPlugin(it.value()))return "Wallpaper ASCII ativo sem registro de recuperação na área "+QString::number(it.key());
    }
    return writeJournal()?QString{}:"Não foi possível remover o registro vazio de recuperação.";
}
QString DesktopBackend::resume(){
    const auto error=loadJournal();if(!error.isEmpty())return error;
    if(!active())return {};
    const auto state=transport_->snapshot();if(!state.valid())return state.error;
    bool adopted=false;for(const auto& e:previous_)if(state.plugins.value(e.id)==e.applied)adopted=true;
    return adopted?QString{}:stop();
}
QString DesktopBackend::replayBirth(){
    const auto state=transport_->snapshot();if(!state.valid())return state.error;QSet<int> ids;
    for(auto it=state.plugins.cbegin();it!=state.plugins.cend();++it)if(it.value()==pluginId())ids.insert(it.key());
    return ids.isEmpty()?"O wallpaper desta versão não está ativo.":transport_->replay(ids,pluginId());
}
}
