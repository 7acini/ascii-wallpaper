#pragma once
#include "scene.h"
#include "scene_registry.h"
#include <QString>
namespace ascii {
class BirthEffect {
    Grid source_;
public:
    void apply(Grid&, double progress, double aspect, const BirthProfile&);
};
// One clock per KDE login, shared by monitors and preserved across service crashes.
class BirthSession {
    QString file_;
    double epoch_ = 0;
    double pauseAt_ = 0, pauseOffset_ = 0;
    bool paused_ = false;
public:
    BirthSession(QString runtimeDirectory, QString session);
    double start(double nowMs, double replayToken = 0);
    double elapsed(double nowMs,bool paused,double replayToken=0);
};
QString loginSessionKey();
double birthProgress(double elapsedSeconds, double durationSeconds);
}
