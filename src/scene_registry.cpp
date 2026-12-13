#include "scene_registry.h"
#include "art_scene.h"
#include "aurora.h"
namespace ascii {
namespace {
const Scene& classic(){static BlackHole s;return s;}
const Scene& art(){static ArtBlackHole s;return s;}
const Scene& aurora(){static Aurora s;return s;}
}
std::span<const SceneInfo> scenes() {
    static const SceneInfo entries[]={
        {"black-hole","Black Hole · Procedural",classic,BirthProfile{}},
        {"black-hole-art","Black Hole · Arte do anexo",art,BirthProfile{.34,-.11,.45}},
        {"aurora","Aurora",aurora,std::nullopt}
    };
    return entries;
}
const SceneInfo* findScene(const QString& id){for(const auto& s:scenes())if(s.id==id)return &s;return nullptr;}
const SceneInfo& sceneInfo(const QString& id){auto* s=findScene(id);return s?*s:scenes().front();}
const Scene& sceneFor(const QString& id){return sceneInfo(id).implementation();}
QString sceneIdFromLegacy(int i){return i==1?"black-hole-art":"black-hole";}
int legacyIndex(const QString& id){return id=="black-hole-art"?1:0;}
const Scene& sceneFor(int index){return sceneFor(sceneIdFromLegacy(index));}
}
