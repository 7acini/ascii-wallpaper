#pragma once
#include "scene.h"
#include <QString>
namespace ascii {
class BirthEffect {
    Grid source_;
public:
    void apply(Grid&, double progress, double aspect, int scene);
};
// One clock per KDE login, shared by monitors and preserved across service crashes.
class BirthSession {
    QString file_;
    double epoch_ = 0;
public:
    BirthSession(QString runtimeDirectory, QString session);
    double start(double nowMs, double replayToken = 0);
};
QString loginSessionKey();
double birthProgress(double elapsedSeconds, double durationSeconds);
}
