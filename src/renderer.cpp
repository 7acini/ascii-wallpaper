#include "renderer.h"
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QPainter>
#include <QElapsedTimer>
namespace ascii {
void GridRenderer::prepare(const Settings& s) {
    if (fontSize_==s.characterSize && palette_==s.palette) return;
    fontSize_=s.characterSize; palette_=s.palette;
    font_=QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font_.setPixelSize(s.characterSize); font_.setStyleHint(QFont::Monospace);
    font_.setFixedPitch(true);
    QFontMetricsF metrics(font_);
    width_=std::ceil(metrics.horizontalAdvance('M')); height_=std::ceil(metrics.height()); ascent_=metrics.ascent();
    const QString ramp=" .:-=+*#%@";
    for (int band=0;band<8;++band) for (int i=0; i<10; ++i) {
        const int index=band*10+i;
        glyphs_[index]=QImage(static_cast<int>(width_), static_cast<int>(height_), QImage::Format_ARGB32_Premultiplied);
        glyphs_[index].fill(Qt::transparent);
        QPainter p(&glyphs_[index]); p.setFont(font_);
        // Constant luminance in monochrome: density of characters carries motion.
        const double warm=band/7.;
        const QColor color=s.palette==0 ? QColor(224,229,231) : s.palette==2 ? QColor(qRound(80+110*warm),qRound(245-115*warm),qRound(175+80*warm)) : QColor(255,qRound(243+(130+i*11-243)*warm),qRound(228+(35+i*9-228)*warm));
        colors_[index]=color.rgb() & 0xffffff;
        p.setPen(color);
        p.drawText(QPointF(0,ascent_),QString(ramp[i]));
    }
}
const QImage& GridRenderer::render(const Scene& scene, QSize size, double seconds, const Settings& settings,double birth) {
    prepare(settings);
    ++generations_;
    if(!sceneInfo(settings.sceneId).birth)birth=1;
    size=size.expandedTo(QSize(1,1));
    if (frame_.size()!=size) frame_=QImage(size,QImage::Format_RGB32);
    const double background=std::clamp((birth-.5)*2,0.,1.);
    frame_.fill(QColor(qRound(5*background),qRound(7*background),qRound(11*background)));
    const int cols=std::max(1,static_cast<int>(size.width()/width_));
    const int rows=std::max(1,static_cast<int>(size.height()/height_));
    grid_.resize(cols,rows);
    QElapsedTimer timing;timing.start();
    scene.generate(grid_, seconds, width_/height_, settings.brightness);
    if(const auto& profile=sceneInfo(settings.sceneId).birth)birth_.apply(grid_,birth,width_/height_,*profile);
    generationMs_=timing.nsecsElapsed()/1e6;timing.restart();
    QPainter p(&frame_);
    const double ox=(size.width()-cols*width_)/2, oy=(size.height()-rows*height_)/2;
    const QString ramp=" .:-=+*#%@";
    for (int y=0;y<rows;++y) for(int x=0;x<cols;++x) {
        auto& cell=grid_.cells[static_cast<size_t>(y)*cols+x];
        const auto index=ramp.indexOf(QChar(cell.glyph))+10*std::clamp(qRound(cell.warmth*7),0,7);
        cell.rgb=colors_[index];
        if (cell.glyph!=' ') p.drawImage(QPointF(ox+x*width_,oy+y*height_),glyphs_[index]);
    }
    p.end();rasterMs_=timing.nsecsElapsed()/1e6;return frame_;
}
}
