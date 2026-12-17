#pragma once
#include <vector>
#include "EnemyKind.h"

// Управляет волнами: надпись "ВОЛНА N" -> бой -> пауза -> следующая волна.
// В обычной игре после последней волны идёт бой с боссом.
// В бесконечном режиме волны не кончаются, и с каждой врагов больше.
// Сам врагов не создаёт, а только говорит, кого пора создать.
class WaveManager {
public:
    enum class State {
        Banner,     // показывается надпись ("ВОЛНА N" или "БОСС"), враги ещё не идут
        Fighting,   // идёт бой с волной
        Cleared,    // волна пройдена, короткая пауза
        BossFight,  // бой с боссом (босса создаёт и ведёт GameWidget)
        Finished    // победа
    };

    WaveManager() { reset(); }

    void setEndless(bool on) { m_endless = on; }   // вызывать перед reset()
    bool isEndless() const { return m_endless; }
    void reset();

    // dt - секунды, alive - сколько врагов сейчас на поле.
    // Возвращает список врагов, которых нужно создать в этом кадре.
    std::vector<EnemyKind> update(double dt, int alive);

    void bossDefeated() { m_state = State::Finished; }

    State state() const { return m_state; }
    bool isBossWave() const { return m_bossWave; }
    int wave() const { return m_bossWave ? waveCount() + 1 : m_wave + 1; }   // номер для игрока (с 1)
    static int waveCount();                                                  // обычных волн в игре
    int enemiesLeft(int alive) const {
        return m_trianglesLeft + m_squaresLeft + m_starsLeft + alive;
    }

    // прозрачность надписи: плавно появляется и исчезает (0..1)
    double bannerOpacity() const;

private:
    void startWave(int index);
    void startBoss();

    State m_state = State::Banner;
    bool m_endless = false;
    bool m_bossWave = false;
    int m_wave = 0;
    double m_timer = 0.0;
    double m_bannerTotal = 2.5;
    int m_trianglesLeft = 0;
    int m_squaresLeft = 0;
    int m_starsLeft = 0;
    double m_triTimer = 0.0;
    double m_sqTimer = 0.0;
    double m_starTimer = 0.0;
    double m_triInterval = 1.0;
    double m_sqInterval = 1.0;
    double m_starInterval = 1.0;
    int m_maxAlive = 14;
};
