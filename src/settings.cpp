#include "settings.h"
#include "scene_registry.h"
#include <QSettings>
#include <algorithm>
#include <cmath>
namespace ascii {
void Settings::sanitize() {
    characterSize=std::clamp(characterSize, 8, 28);
    speed=std::isfinite(speed) ? std::clamp(speed, 0.0, 3.0) : 1.0;
    brightness=std::isfinite(brightness) ? std::clamp(brightness, 0.2, 2.0) : 1.0;
    palette=std::clamp(palette, 0, 2); fps=std::clamp(fps, 10, 60);
    if(!findScene(sceneId))sceneId="black-hole";
    birthDuration=std::isfinite(birthDuration) ? std::clamp(birthDuration,0.,30.) : 8.;
}
Settings Settings::load() {
    QSettings q; Settings s;
    s.characterSize=q.value("characterSize",13).toInt();
    s.speed=q.value("speed",1.0).toDouble(); s.brightness=q.value("brightness",1.0).toDouble();
    s.palette=q.value("palette",0).toInt(); s.fps=q.value("fps",30).toInt();
    s.sceneId=q.value("sceneId").toString();
    if(s.sceneId.isEmpty())s.sceneId=sceneIdFromLegacy(q.value("scene",0).toInt());
    s.birthDuration=q.value("birthDuration",8.).toDouble();s.sanitize();return s;
}
void Settings::save() const {
    QSettings q;
    q.setValue("characterSize",characterSize); q.setValue("speed",speed);
    q.setValue("brightness",brightness); q.setValue("palette",palette); q.setValue("fps",fps);
    q.setValue("sceneId",sceneId);q.setValue("scene",legacyIndex(sceneId));
    q.setValue("birthDuration",birthDuration);q.sync();
}
QString paletteId(int index){return index==1?"amber":index==2?"aurora":"monochrome";}
int paletteIndex(const QString& id){return id=="monochrome"?0:id=="amber"?1:id=="aurora"?2:-1;}
}
