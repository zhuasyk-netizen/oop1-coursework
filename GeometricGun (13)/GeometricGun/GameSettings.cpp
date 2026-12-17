#include "GameSettings.h"
#include <QSettings>

namespace {
const char* kKeyNames[5] = {"controls/up", "controls/down", "controls/left", "controls/right",
                            "controls/reload"};
}

void GameSettings::load() {
    QSettings s("GeometricGun", "GeometricGun");
    playerName = s.value("player/name", playerName).toString();

    screenShake = s.value("options/shake", true).toBool();
    effects = s.value("options/effects", true).toBool();
    showFps = s.value("options/fps", false).toBool();
    fullscreen = s.value("options/fullscreen", false).toBool();
    fpsLimit = s.value("options/fpsLimit", 60).toInt();
    if (fpsLimit != 30 && fpsLimit != 60 && fpsLimit != 120)
        fpsLimit = 60;

    masterVolume = s.value("audio/master", 80).toInt();
    musicVolume = s.value("audio/music", 60).toInt();
    sfxVolume = s.value("audio/sfx", 80).toInt();

    const int defaults[5] = {'W', 'S', 'A', 'D', 'R'};
    for (int i = 0; i < 5; ++i)
        keys[i] = s.value(kKeyNames[i], defaults[i]).toInt();

    bestScore[0] = s.value("records/campaign/score", 0).toInt();
    bestName[0] = s.value("records/campaign/name", "").toString();
    bestScore[1] = s.value("records/endless/score", 0).toInt();
    bestName[1] = s.value("records/endless/name", "").toString();
}

void GameSettings::save() const {
    QSettings s("GeometricGun", "GeometricGun");
    s.setValue("player/name", playerName);

    s.setValue("options/shake", screenShake);
    s.setValue("options/effects", effects);
    s.setValue("options/fps", showFps);
    s.setValue("options/fullscreen", fullscreen);
    s.setValue("options/fpsLimit", fpsLimit);

    s.setValue("audio/master", masterVolume);
    s.setValue("audio/music", musicVolume);
    s.setValue("audio/sfx", sfxVolume);

    for (int i = 0; i < 5; ++i)
        s.setValue(kKeyNames[i], keys[i]);

    s.setValue("records/campaign/score", bestScore[0]);
    s.setValue("records/campaign/name", bestName[0]);
    s.setValue("records/endless/score", bestScore[1]);
    s.setValue("records/endless/name", bestName[1]);
}
