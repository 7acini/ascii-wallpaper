#include "birth.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QLockFile>
#include <QSaveFile>
#include <string_view>
namespace ascii {
namespace {
double smooth(double lo,double hi,double value) {
    const double t=std::clamp((value-lo)/(hi-lo),0.,1.);return t*t*(3-2*t);
}
}
double birthProgress(double elapsed,double duration) { return duration<=0 ? 1. : std::clamp(elapsed/duration,0.,1.); }
void BirthEffect::apply(Grid& grid,double progress,double aspect,const BirthProfile& profile) {
    if(progress>=1)return;
    if(progress<=0){for(auto& cell:grid.cells)cell={};return;}
    source_=grid;
    constexpr std::string_view ramp=" .:-=+*#%@";
    const double scale=std::max(1.,std::min(grid.columns*aspect/(16./9.),double(grid.rows)));
    const double cx=grid.columns*.5+profile.offsetX*(16./9.)*scale/aspect;
    const double cy=grid.rows*.5+profile.offsetY*scale;
    const double growth=.035+.965*smooth(.06,.90,progress);
    const double horizon=profile.horizon*growth;
    const double reveal=smooth(.04,.74,progress);
    for(int row=0;row<grid.rows;++row)for(int col=0;col<grid.columns;++col) {
        const double sx=cx+(col-cx)/growth,sy=cy+(row-cy)/growth;
        Cell cell{}; double light=0;
        if(sx>=0 && sy>=0 && sx<grid.columns-1 && sy<grid.rows-1) {
            const int x=int(sx),y=int(sy);const double fx=sx-x,fy=sy-y;
            double warm=0;
            for(int oy=0;oy<2;++oy)for(int ox=0;ox<2;++ox) {
                const auto& sample=source_.cells[size_t(y+oy)*grid.columns+x+ox];
                const double weight=(ox?fx:1-fx)*(oy?fy:1-fy);
                light+=sample.intensity*weight;warm+=sample.warmth*weight;
            }
            light*=reveal;cell.warmth=float(warm);
        }
        const double dx=(col-cx)*aspect/scale,dy=(row-cy)/scale;
        const double radius=std::hypot(dx,dy),angle=std::atan2(dy,dx);
        const double width=.008+.018*(1-progress);
        const double ring=std::exp(-std::pow((radius-horizon)/width,2))
            *smooth(0,.10,progress)*(1-smooth(.30,.72,progress))
            *(.60+.40*std::cos(3*angle-progress*25));
        if(ring>light){light=ring;cell.warmth=.15f;}
        light=std::clamp(light,0.,1.);
        cell.intensity=float(light);cell.glyph=ramp[size_t(light*(ramp.size()-1))];
        grid.cells[size_t(row)*grid.columns+col]=cell;
    }
}
QString loginSessionKey() {
    const auto id=qEnvironmentVariable("XDG_SESSION_ID");
    return !id.isEmpty() ? id : qEnvironmentVariable("WAYLAND_DISPLAY")+":"+qEnvironmentVariable("DISPLAY");
}
BirthSession::BirthSession(QString runtime,QString session) {
    const auto name=QCryptographicHash::hash(session.toUtf8(),QCryptographicHash::Sha256).toHex();
    QDir().mkpath(runtime+"/ascii-wallpapers");
    file_=runtime+"/ascii-wallpapers/birth-"+QString::fromLatin1(name)+".start";
}
double BirthSession::start(double now,double replay) {
    if(epoch_>0 && replay<=epoch_)return epoch_;
    QLockFile lock(file_+".lock");
    if(!lock.tryLock(100))return epoch_>0 ? epoch_ : now;
    QFile old(file_);double saved=0;
    if(old.open(QIODevice::ReadOnly))saved=old.readAll().trimmed().toDouble();
    epoch_=saved>0 && saved<=now ? saved : now;
    if(replay>epoch_ && replay<=now)epoch_=replay;
    QSaveFile out(file_);
    if(out.open(QIODevice::WriteOnly)){out.write(QByteArray::number(epoch_,'f',0));out.commit();}
    return epoch_;
}
double BirthSession::elapsed(double now,bool paused,double replay) {
    const double previous=epoch_;
    const double epoch=start(now,replay);
    if(previous!=epoch){pauseAt_=now;pauseOffset_=0;paused_=paused;}
    if(paused!=paused_){if(paused)pauseAt_=now;else pauseOffset_+=now-pauseAt_;paused_=paused;}
    return std::max(0.,((paused_?pauseAt_:now)-epoch-pauseOffset_)/1000.);
}
}
