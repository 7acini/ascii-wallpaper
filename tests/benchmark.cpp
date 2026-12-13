#include "renderer.h"
#include "scene_registry.h"
#include <QGuiApplication>
#include <QElapsedTimer>
#include <QTextStream>
#include <time.h>
int main(int argc,char** argv){
    QGuiApplication app(argc,argv);QTextStream out(stdout);
    for(const auto& info:ascii::scenes()){
        ascii::GridRenderer renderer;ascii::Settings s;s.characterSize=9;s.sceneId=info.id;s.palette=info.id=="aurora"?2:1;
        auto cpuTime=[](){timespec time{};clock_gettime(CLOCK_THREAD_CPUTIME_ID,&time);return time.tv_sec*1000.+time.tv_nsec/1e6;};
        double generation=0,raster=0,total=0,cpu=0;constexpr int count=120;
        for(int n=-10;n<count;++n){QElapsedTimer timer;timer.start();const auto before=cpuTime();renderer.render(ascii::sceneFor(info.id),{1920,1080},(n+10)/30.,s);const auto elapsed=timer.nsecsElapsed()/1e6;const auto cpuElapsed=cpuTime()-before;if(n>=0){generation+=renderer.generationMs();raster+=renderer.rasterMs();total+=elapsed;cpu+=cpuElapsed;}}
        out<<info.id<<" 1920x1080 glyph=9 frames="<<count<<" generation_ms="<<generation/count<<" raster_ms="<<raster/count<<" total_wall_ms="<<total/count<<" thread_cpu_ms="<<cpu/count<<Qt::endl;
    }
}
