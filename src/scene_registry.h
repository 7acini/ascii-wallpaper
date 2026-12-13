#pragma once
#include "scene.h"
#include <QString>
#include <span>
#include <optional>
namespace ascii {
struct BirthProfile { double offsetX=0,offsetY=0,horizon=.24; };
struct SceneInfo {
    QString id, name;
    const Scene& (*implementation)();
    std::optional<BirthProfile> birth;
};
std::span<const SceneInfo> scenes();
const SceneInfo* findScene(const QString& id);
const SceneInfo& sceneInfo(const QString& id);
const Scene& sceneFor(const QString& id);
QString sceneIdFromLegacy(int index);
int legacyIndex(const QString& id);
}
