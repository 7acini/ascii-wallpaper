#include "scene_registry.h"
#include "art_scene.h"
#include "aurora.h"
namespace ascii {
namespace {
const Scene& art(){static ArtBlackHole s;return s;}
const Scene& aurora(){static Aurora s;return s;}
}
std::span<const SceneInfo> scenes() {
    static const SceneInfo entries[]={
        {"black-hole","Black Hole",art,BirthProfile{.34,-.11,.45}},
        {"aurora","Aurora",aurora,std::nullopt}
    };
    return entries;
}
const SceneInfo* findScene(const QString& id){
    // Keep older preferences and shared presets readable without exposing a duplicate scene.
    const auto canonical=id=="black-hole-art"?QString("black-hole"):id;
    for(const auto& s:scenes())if(s.id==canonical)return &s;
    return nullptr;
}
const SceneInfo& sceneInfo(const QString& id){auto* s=findScene(id);return s?*s:scenes().front();}
const Scene& sceneFor(const QString& id){return sceneInfo(id).implementation();}
QString sceneIdFromLegacy(int){return "black-hole";}
int legacyIndex(const QString& id){return sceneInfo(id).id=="black-hole"?1:0;}
const Scene& sceneFor(int index){return sceneFor(sceneIdFromLegacy(index));}
}
