#pragma once
#include <QPointF>
#include <memory>
#include <vector>
#include "EnemyKind.h"
#include "LaserBeam.h"
#include "Projectile.h"
#include "SoundId.h"

// Просьба врага призвать помощника в точке pos
struct SummonRequest {
    EnemyKind kind;
    QPointF pos;
};

// Всё, что враг "создаёт" за кадр: пули, лучи, призванные помощники.
// Враг сам ничего не добавляет в игру - он отдаёт это окну игры.
struct EnemyActions {
    std::vector<std::unique_ptr<Projectile>> bullets;
    std::vector<std::unique_ptr<LaserBeam>> beams;
    std::vector<SummonRequest> summons;
    std::vector<Sound> sounds;   // какие звуки проиграть
};
