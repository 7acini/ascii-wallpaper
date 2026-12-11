#include "scene.h"
#include <string_view>

namespace ascii {
namespace {
double gauss(double x, double width) { return std::exp(-x*x/(width*width)); }
double smooth(double lo, double hi, double v) {
    const double t = std::clamp((v-lo)/(hi-lo), 0.0, 1.0);
    return t*t*(3-2*t);
}
}
double BlackHole::angularSpeed(double radius) { return 0.34 / std::pow(std::max(radius, 0.4), 0.65); }
double BlackHole::filament(double r, double a, double t) {
    // Advect a fixed, continuous spiral field. No per-frame randomness.
    const double phase = a - t * angularSpeed(r);
    const double strands = 0.5 + 0.5 * std::cos(7*phase + 12*r + 0.9*std::sin(3*phase-4*r));
    const double fine = 0.5 + 0.5 * std::cos(19*phase - 26*r);
    const double knot = std::pow(0.5+0.5*std::cos(phase+1.1), 8);
    return 0.12 + 0.52*std::pow(strands, 3) + 0.12*fine + 0.24*knot;
}
void BlackHole::generate(Grid& grid, double time, double aspect, double brightness) const {
    constexpr std::string_view ramp = " .:-=+*#%@";
    const double scale = std::max(1.0, std::min(grid.columns*aspect/5.6, grid.rows/3.5));
    for (int row=0; row<grid.rows; ++row) {
        for (int col=0; col<grid.columns; ++col) {
            const double px = (col+0.5-grid.columns*0.5)*aspect/scale;
            const double py = (row+0.5-grid.rows*0.5)/scale;
            // A small tilt, in physical (font-corrected) coordinates.
            const double x = 0.988*px - 0.154*py;
            const double y = 0.154*px + 0.988*py;
            const double sphere = std::hypot(x, y);
            const double r = std::hypot(x, y/0.245);
            const double a = std::atan2(y/0.245, x);
            const double envelope = smooth(0.72, 0.96, r)*(1-smooth(1.85, 2.5, r));
            const double disc = envelope*filament(r, a, time)*(0.84+0.16*std::cos(a));
            // Lensed rear disc above and below the stable shadow.
            const double arcR = std::hypot(x, y/0.91);
            const double arcA = std::atan2(y/0.91, x);
            const double arcEnvelope = gauss(arcR-0.91, 0.115);
            const double arc = arcEnvelope*(0.32+0.68*std::abs(std::sin(arcA)))
                *filament(1.15+(arcR-0.91)*1.6, arcA, time)*(y<0 ? 1.10 : 0.66);
            // Rear surface is occluded by the shadow.
            double light = sphere > 0.77 ? disc : 0.0;
            light = std::max(light, arc);
            light *= smooth(0.72, 0.80, sphere);
            // Project the near surface separately: it crosses the lower part of
            // the shadow, while the central dark region stays fixed.
            const double fy=(y-0.11)/0.19;
            const double fr=std::hypot(x,fy);
            const double fa=std::atan2(fy,x);
            const double front=smooth(0.82,1.02,fr)*(1-smooth(2.0,2.5,fr))
                *smooth(0.08,0.18,y)*filament(fr,fa,time)*0.90;
            light=std::max(light,front);
            light = std::clamp(light*brightness*1.55, 0.0, 1.0);
            auto& cell = grid.cells[static_cast<size_t>(row)*grid.columns+col];
            cell.intensity = static_cast<float>(light);
            cell.warmth = 1;
            cell.glyph = ramp[static_cast<size_t>(light*(ramp.size()-1))];
        }
    }
}
}
