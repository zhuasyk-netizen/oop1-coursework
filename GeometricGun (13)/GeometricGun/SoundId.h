#pragma once

// Список звуковых эффектов игры. Порядок должен совпадать с таблицей в AudioManager.cpp.
enum class Sound {
    PistolShot, ShotgunShot, LaserShot, PlasmaShot,                 // выстрелы героя
    Explosion, EnemyHit, ShieldBlock, EnemyDie, PlayerHurt,         // попадания и урон
    Pickup, Reload, EnemyShoot,
    BossLand, BossDash, LaserWarn, LaserFire, BossRing, BossRoar,   // босс
    WaveStart, UiMove, UiClick, Victory, GameOver,                  // интерфейс и события
    Count
};

// Музыка
enum class Music { None, Menu, Game, Boss };
