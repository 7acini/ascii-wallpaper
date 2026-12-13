#pragma once
#include "scene.h"
#include "settings.h"
#include "birth.h"
#include <QImage>
#include <QFont>
#include <QSize>
#include <array>
namespace ascii {
class GridRenderer {
    Grid grid_;
    QFont font_;
    int fontSize_ = 0, palette_ = -1;
    double width_ = 0, height_ = 0, ascent_ = 0;
    std::array<QImage, 80> glyphs_;
    std::array<std::uint32_t, 80> colors_{};
    QImage frame_;
    BirthEffect birth_;
    quint64 generations_ = 0;
    double generationMs_=0,rasterMs_=0;
    void prepare(const Settings&);
public:
    const QImage& render(const Scene&, QSize, double seconds, const Settings&, double birth = 1);
    const QImage& frame() const { return frame_; }
    const Grid& grid() const { return grid_; }
    quint64 generationCount() const { return generations_; }
    double generationMs() const { return generationMs_; }
    double rasterMs() const { return rasterMs_; }
};
}
