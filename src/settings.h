#pragma once
#include <QString>
namespace ascii {
struct Settings {
    int characterSize = 13;
    double speed = 1.0, brightness = 1.0;
    int palette = 0, fps = 30;
    QString sceneId = "black-hole";
    double birthDuration = 8;
    void sanitize();
    static Settings load();
    void save() const;
};
QString paletteId(int index);
int paletteIndex(const QString& id);
}
