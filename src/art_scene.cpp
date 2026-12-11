#include "art_scene.h"
#include <QResource>
#include <string_view>

static void initializeArtResource() { Q_INIT_RESOURCE(assets); }
namespace ascii {
namespace {
double mix(double a,double b,double t) { return a+(b-a)*t; }
double smooth(double lo,double hi,double v) {
    const double t=std::clamp((v-lo)/(hi-lo),0.0,1.0);return t*t*(3-2*t);
}
}
ArtBlackHole::ArtBlackHole() {
    initializeArtResource();
    const QImage source(":/ascii/black-hole-ascii.png");
    // Area averaging removes the baked glyphs: only the composition's emission
    // envelope remains. Every output glyph is generated afresh by our renderer.
    envelope_=source.scaled(150,84,Qt::IgnoreAspectRatio,Qt::SmoothTransformation).convertToFormat(QImage::Format_RGB32);
}
void ArtBlackHole::generate(Grid& grid,double time,double aspect,double brightness) const {
    if(envelope_.isNull()) { BlackHole{}.generate(grid,time,aspect,brightness);return; }
    constexpr std::string_view ramp=" .:-=+*#%@";
    const double physicalWidth=grid.columns*aspect;
    const double scale=std::max(1.0,std::min(physicalWidth/(16.0/9.0),double(grid.rows)));
    for(int row=0;row<grid.rows;++row) for(int col=0;col<grid.columns;++col) {
        auto& cell=grid.cells[static_cast<size_t>(row)*grid.columns+col];
        const double u=((col+.5)*aspect-physicalWidth*.5)/scale/(16.0/9.0)+.5;
        const double v=(row+.5-grid.rows*.5)/scale+.5;
        cell={};
        if(u<0 || u>=1 || v<0 || v>=1)continue;
        const double sx=u*(envelope_.width()-1),sy=v*(envelope_.height()-1);
        const int ix=int(sx),iy=int(sy);
        const double fx=sx-ix,fy=sy-iy;
        double channels[3]{};
        for(int channel=0;channel<3;++channel) {
            const auto sample=[&](int x,int y){const QRgb c=envelope_.pixel(std::min(x,envelope_.width()-1),std::min(y,envelope_.height()-1));return channel==0?qRed(c):(channel==1?qGreen(c):qBlue(c));};
            channels[channel]=mix(mix(sample(ix,iy),sample(ix+1,iy),fx),mix(sample(ix,iy+1),sample(ix+1,iy+1),fx),fy)/255.;
        }
        const double luminance=.2126*channels[0]+.7152*channels[1]+.0722*channels[2];
        // Coordinates in physical image units around the right-hand shadow.
        const double px=(u-.84)*(16.0/9.0),py=v-.39;
        const double x=.951*px-.309*py,y=.309*px+.951*py;
        const double discRadius=std::hypot(x,y/.22)/.45;
        const double discAngle=std::atan2(y/.22,x);
        const double arcRadius=std::hypot(px,py)/.45;
        const double arcAngle=std::atan2(py,px);
        const double arcWeight=smooth(.10,.22,std::abs(y));
        const double disc=BlackHole::filament(discRadius,discAngle,time);
        const double arc=BlackHole::filament(1.1+(arcRadius-1)*.35,arcAngle,time);
        const double flowing=mix(disc,arc,arcWeight);
        // The immutable envelope keeps the shadow and arcs in place; coherent
        // angular advection transports strands rather than randomizing cells.
        const double emission=std::pow(std::clamp(luminance*2.5,0.0,1.0),.68);
        const double light=std::clamp(emission*(.26+1.05*flowing)*brightness,0.0,1.0);
        cell.intensity=float(light);
        cell.glyph=ramp[size_t(light*(ramp.size()-1))];
        cell.warmth=float(smooth(.25,.70,(channels[0]-channels[2])/std::max(channels[0],.001)));
    }
}
const Scene& sceneFor(int index) {
    static const BlackHole classic;
    static const ArtBlackHole art;
    return index==1 ? static_cast<const Scene&>(art) : static_cast<const Scene&>(classic);
}
}
