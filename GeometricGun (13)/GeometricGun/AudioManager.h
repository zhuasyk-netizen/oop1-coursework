#pragma once
#include <memory>
#include "SoundId.h"

// Звук и музыка игры. Внутри использует Qt Multimedia (QSoundEffect).
// Если модуль Qt Multimedia не установлен, игра собирается без звука,
// а все методы этого класса просто ничего не делают.
class AudioManager {
public:
    AudioManager();
    ~AudioManager();

    bool isAvailable() const;                              // есть ли звук вообще

    // громкость в процентах (0..100): общая, музыка, эффекты
    void setVolumes(int master, int music, int sfx);

    void play(Sound sound, double gain = 1.0);             // проиграть эффект
    void playMusic(Music track);                           // включить трек (если уже играет - ничего не делает)
    void setMusicDucked(bool ducked);                      // приглушить музыку (на паузе)

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
