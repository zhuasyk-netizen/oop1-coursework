#pragma once
#include "Enemy.h"

// Квадрат со щитом: медленный, много здоровья.
// Всегда поворачивается лицом к игроку (но не мгновенно), а спереди у него щит:
// пули в щит не наносят урона. Нужно обойти квадрат и стрелять сзади или сбоку.
class SquareEnemy : public Enemy {
public:
    explicit SquareEnemy(const QPointF& pos);

    void draw(QPainter& p) const override;
    QColor effectColor() const override { return QColor(170, 110, 230); }
    bool blocksShot(const QPointF& from) override;   // переопределяем: щит
    double dropChance() const override { return 0.30; }   // сильный враг - чаще аптечка

protected:
    void think(double dt) override;

private:
    double m_facing = 0.0;        // куда смотрит квадрат (радианы)
    bool m_hasFacing = false;
    double m_shieldFlash = 0.0;   // вспышка щита, когда он поймал пулю
};
