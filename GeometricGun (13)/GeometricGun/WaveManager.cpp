#include "WaveManager.h"
#include <algorithm>

namespace {
// Описание волны: сколько врагов каждого вида и как часто они появляются
struct WaveDef {
    int triangles;  double triFirst;  double triInterval;
    int squares;    double sqFirst;   double sqInterval;
    int stars;      double starFirst; double starInterval;
};

// Обычная игра. Здесь удобно менять сложность (секунды: первый враг через ..., потом раз в ...)
const WaveDef kWaves[] = {
    //  треугольники        квадраты            звёзды
    {20, 0.3, 1.1,          0, 0.0, 0.0,        0, 0.0, 0.0},   // волна 1: много треугольников
    {16, 0.5, 1.1,          6, 2.0, 5.0,        0, 0.0, 0.0},   // волна 2: квадраты + много треугольников
    {20, 1.0, 1.0,          5, 4.0, 7.0,        8, 1.0, 3.5},   // волна 3: звёзды, квадраты, много треугольников
};
constexpr int kWaveCount = static_cast<int>(sizeof(kWaves) / sizeof(kWaves[0]));
constexpr int kMaxAlive = 14;           // не больше стольких врагов одновременно
constexpr double kBannerTime = 2.5;     // сколько показывается надпись "ВОЛНА N"
constexpr double kBossBannerTime = 3.2; // надпись "БОСС" дольше
constexpr double kFadeIn = 0.4;         // плавное появление надписи
constexpr double kFadeOut = 0.7;        // плавное исчезновение надписи
constexpr double kBannerMaxOpacity = 0.85;
constexpr double kClearedTime = 2.0;    // пауза после победы в волне

// Бесконечный режим: волна номер n (с 1), чем больше n, тем больше врагов и чаще они идут
WaveDef endlessWave(int n) {
    WaveDef d{};
    d.triangles = 6 + 4 * n;
    d.triFirst = 0.3;
    d.triInterval = std::max(0.35, 1.1 - 0.05 * n);
    d.squares = std::max(0, 2 * n - 2);
    d.sqFirst = 2.0;
    d.sqInterval = std::max(2.0, 5.0 - 0.3 * n);
    d.stars = std::max(0, 2 * n - 4);
    d.starFirst = 3.0;
    d.starInterval = std::max(1.5, 3.5 - 0.2 * n);
    return d;
}
}

int WaveManager::waveCount() { return kWaveCount; }

void WaveManager::reset() {
    m_bossWave = false;
    startWave(0);
}

void WaveManager::startWave(int index) {
    m_wave = index;
    const WaveDef d = m_endless ? endlessWave(index + 1) : kWaves[index];
    m_trianglesLeft = d.triangles;
    m_squaresLeft = d.squares;
    m_starsLeft = d.stars;
    m_triTimer = d.triFirst;
    m_sqTimer = d.sqFirst;
    m_starTimer = d.starFirst;
    m_triInterval = d.triInterval;
    m_sqInterval = d.sqInterval;
    m_starInterval = d.starInterval;
    m_maxAlive = m_endless ? std::min(30, 12 + 2 * (index + 1)) : kMaxAlive;
    m_state = State::Banner;
    m_bannerTotal = kBannerTime;
    m_timer = m_bannerTotal;
}

void WaveManager::startBoss() {
    m_bossWave = true;
    m_trianglesLeft = m_squaresLeft = m_starsLeft = 0;
    m_state = State::Banner;
    m_bannerTotal = kBossBannerTime;
    m_timer = m_bannerTotal;
}

double WaveManager::bannerOpacity() const {
    if (m_state != State::Banner)
        return 0.0;
    const double elapsed = m_bannerTotal - m_timer;
    double a = 1.0;
    if (elapsed < kFadeIn)
        a = elapsed / kFadeIn;
    else if (m_timer < kFadeOut)
        a = m_timer / kFadeOut;
    return std::clamp(a, 0.0, 1.0) * kBannerMaxOpacity;
}

std::vector<EnemyKind> WaveManager::update(double dt, int alive) {
    std::vector<EnemyKind> spawn;

    switch (m_state) {
    case State::Banner:
        m_timer -= dt;
        if (m_timer <= 0.0)
            m_state = m_bossWave ? State::BossFight : State::Fighting;
        break;

    case State::Fighting: {
        auto canSpawn = [&]() { return alive + static_cast<int>(spawn.size()) < m_maxAlive; };

        if (m_trianglesLeft > 0) {
            m_triTimer -= dt;
            if (m_triTimer <= 0.0 && canSpawn()) {
                spawn.push_back(EnemyKind::Triangle);
                --m_trianglesLeft;
                m_triTimer = m_triInterval;
            }
        }
        if (m_squaresLeft > 0) {
            m_sqTimer -= dt;
            if (m_sqTimer <= 0.0 && canSpawn()) {
                spawn.push_back(EnemyKind::Square);
                --m_squaresLeft;
                m_sqTimer = m_sqInterval;
            }
        }
        if (m_starsLeft > 0) {
            m_starTimer -= dt;
            if (m_starTimer <= 0.0 && canSpawn()) {
                spawn.push_back(EnemyKind::Star);
                --m_starsLeft;
                m_starTimer = m_starInterval;
            }
        }

        // все враги волны созданы и убиты -> волна пройдена
        if (m_trianglesLeft == 0 && m_squaresLeft == 0 && m_starsLeft == 0 &&
            alive == 0 && spawn.empty()) {
            m_state = State::Cleared;
            m_timer = kClearedTime;
        }
        break;
    }

    case State::Cleared:
        m_timer -= dt;
        if (m_timer <= 0.0) {
            if (m_endless || m_wave + 1 < kWaveCount)
                startWave(m_wave + 1);      // в бесконечном режиме волны никогда не кончаются
            else
                startBoss();                // обычные волны кончились - выходит босс
        }
        break;

    case State::BossFight:
    case State::Finished:
        break;
    }
    return spawn;
}
