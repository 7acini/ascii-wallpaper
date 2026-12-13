#include "aurora.h"
#include <string_view>
namespace ascii {
void Aurora::generate(Grid& grid,double time,double aspect,double brightness) const {
    constexpr std::string_view ramp=" .:-=+*#%@";
    const double height=std::max(1,grid.rows);
    for(int y=0;y<grid.rows;++y)for(int x=0;x<grid.columns;++x){
        const double u=(x+.5-grid.columns*.5)*aspect/height,v=(y+.5)/height;
        double light=0,warm=0;
        for(int layer=0;layer<3;++layer){
            // Advected waves and continuous folds; no per-frame random numbers.
            const double phase=u*5.5-time*(.17+.045*layer)+layer*1.9;
            const double ridge=.39+layer*.075+.09*std::sin(phase)+.045*std::sin(phase*2.3+layer);
            const double distance=v-ridge;
            const double curtain=distance<0 ? std::exp(distance/(.11+.025*layer)) : std::exp(-distance/.025);
            const double folds=.20+.80*std::pow(.5+.5*std::sin(phase*8+.9*std::sin(phase*2)),2);
            const double glimmer=.72+.28*std::sin(u*17-time*.9+layer);
            const double value=curtain*folds*glimmer*(.85-layer*.17);
            if(value>light){light=value;warm=std::clamp((ridge-v)*3+.25*layer+.25,0.,1.);}
        }
        light=std::clamp(light*brightness*1.5,0.,1.);
        auto& cell=grid.cells[size_t(y)*grid.columns+x];
        cell.intensity=float(light);cell.warmth=float(warm);cell.glyph=ramp[size_t(light*(ramp.size()-1))];
    }
}
}
