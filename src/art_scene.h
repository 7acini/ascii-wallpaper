#pragma once
#include "scene.h"
#include <QImage>
namespace ascii {
// A fixed emission envelope from the reference art, with procedural advected light.
class ArtBlackHole final : public Scene {
    QImage envelope_;
public:
    ArtBlackHole();
    bool valid() const { return !envelope_.isNull(); }
    void generate(Grid&, double seconds, double cellAspect, double brightness) const override;
};
const Scene& sceneFor(int index);
}
