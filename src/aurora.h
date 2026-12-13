#pragma once
#include "scene.h"
namespace ascii {
class Aurora final : public Scene {
public:
    void generate(Grid&,double seconds,double cellAspect,double brightness) const override;
};
}
