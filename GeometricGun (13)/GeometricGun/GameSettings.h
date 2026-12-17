#pragma once
#include <QString>

// Настройки игры, имя героя, управление и рекорды. Хранятся между запусками (QSettings).
// Индексы рекордов: 0 - обычная игра, 1 - бесконечный режим.
struct GameSettings {
    QString playerName = "Игрок";

    // видео
    bool screenShake = true;     // дрожание экрана
    bool effects = true;         // частицы и вспышки
    bool showFps = false;        // счётчик кадров
    bool fullscreen = false;     // полный экран
    int fpsLimit = 60;           // ограничение кадров: 30, 60 или 120

    // звук (в процентах)
    int masterVolume = 80;
    int musicVolume = 60;
    int sfxVolume = 80;

    // управление: вверх, вниз, влево, вправо, перезарядка (коды клавиш Qt; буквы - ASCII)
    int keys[5] = {'W', 'S', 'A', 'D', 'R'};

    int bestScore[2] = {0, 0};
    QString bestName[2];

    void load();
    void save() const;
};
