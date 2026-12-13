#include "preset.h"
#include "scene_registry.h"
#include <QJsonDocument>
#include <QFile>
#include <QSaveFile>
#include <cmath>
namespace ascii {
QJsonObject exportPreset(const Settings& value){
    auto s=value;s.sanitize();
    return {{"format","ascii-wallpaper-preset"},{"version",1},{"scene",s.sceneId},{"palette",paletteId(s.palette)},
        {"characterSize",s.characterSize},{"brightness",s.brightness},{"speed",s.speed},{"fps",s.fps},{"birthDuration",s.birthDuration}};
}
bool importPreset(const QJsonObject& obj,Settings& target,QString& error){
    auto fail=[&](QString message){error=message;return false;};
    if(obj["format"].toString()!="ascii-wallpaper-preset")return fail("Formato de preset inválido.");
    if(!obj["version"].isDouble() || obj["version"].toDouble()!=1)return fail("Versão de preset incompatível (esperada: 1).");
    if(!findScene(obj["scene"].toString()))return fail("Cena desconhecida: "+obj["scene"].toString());
    const int palette=paletteIndex(obj["palette"].toString());
    if(palette<0)return fail("Paleta desconhecida.");
    for(auto key:{"characterSize","brightness","speed","fps"})
        if(!obj[key].isDouble() || !std::isfinite(obj[key].toDouble()))return fail(QString("Valor inválido: ")+key);
    auto integer=[&](const char* key){const auto v=obj[key].toDouble();return v==std::floor(v);};
    if(!integer("fps")||!integer("characterSize"))return fail("FPS e tamanho devem ser inteiros.");
    Settings candidate;candidate.sceneId=obj["scene"].toString();candidate.palette=palette;
    // Bounds before conversion prevent integer overflow in malformed files.
    if(obj["characterSize"].toDouble()<8 || obj["characterSize"].toDouble()>28 || obj["fps"].toDouble()<10 || obj["fps"].toDouble()>60)
        return fail("Tamanho permitido: 8–28 px; FPS permitido: 10–60.");
    candidate.characterSize=obj["characterSize"].toInt();candidate.fps=obj["fps"].toInt();
    candidate.brightness=obj["brightness"].toDouble();candidate.speed=obj["speed"].toDouble();
    if(candidate.brightness<.2 || candidate.brightness>2 || candidate.speed<0 || candidate.speed>3)return fail("Brilho ou velocidade fora do intervalo permitido.");
    if(obj.contains("birthDuration")){
        if(!obj["birthDuration"].isDouble() || !std::isfinite(obj["birthDuration"].toDouble()) || obj["birthDuration"].toDouble()<0 || obj["birthDuration"].toDouble()>30)return fail("Duração de nascimento inválida.");
        candidate.birthDuration=obj["birthDuration"].toDouble();
    }
    candidate.sanitize();target=candidate;error.clear();return true;
}
bool readPreset(const QString& path,Settings& target,QString& error){
    QFile f(path);if(!f.open(QIODevice::ReadOnly)){error=f.errorString();return false;}
    if(f.size()>65536){error="Preset excede o limite de 64 KiB.";return false;}
    QJsonParseError parse;const auto doc=QJsonDocument::fromJson(f.readAll(),&parse);
    if(parse.error!=QJsonParseError::NoError || !doc.isObject()){error="Arquivo JSON inválido: "+parse.errorString();return false;}
    return importPreset(doc.object(),target,error);
}
bool writePreset(const QString& path,const Settings& s,QString& error){
    QSaveFile f(path);if(!f.open(QIODevice::WriteOnly)){error=f.errorString();return false;}
    const auto bytes=QJsonDocument(exportPreset(s)).toJson();
    if(f.write(bytes)!=bytes.size() || !f.commit()){error=f.errorString();return false;}error.clear();return true;
}
}
