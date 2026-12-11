#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ascii {
struct Cell { char glyph = ' '; float intensity = 0; std::uint32_t rgb = 0xe0e5e7; float warmth = 1; };
struct Grid {
    int columns = 0, rows = 0;
    std::vector<Cell> cells;
    void resize(int c, int r) {
        columns = c; rows = r;
        cells.resize(static_cast<size_t>(c) * r);
    }
};
class Scene {
public:
    virtual ~Scene() = default;
    virtual void generate(Grid&, double seconds, double cellAspect, double brightness) const = 0;
};
class BlackHole final : public Scene {
public:
    void generate(Grid&, double seconds, double cellAspect, double brightness) const override;
    static double filament(double radius, double angle, double seconds);
    static double angularSpeed(double radius);
};
class Timeline {
    double seconds_ = 0;
public:
    void advance(double elapsed, double speed) { seconds_ += std::max(0.0, elapsed) * speed; }
    double seconds() const { return seconds_; }
};
}
