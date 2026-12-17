#pragma once
#include "Enemy.h"

// Звезда: держится на расстоянии, покачивается из стороны в сторону
// и стреляет в игрока примерно два раза в секунду.
class StarEnemy : public Enemy {
public:
    explicit StarEnemy(const QPointF& pos);

    void draw(QPainter& p) const override;
    QColor effectColor() const override { return QColor(255, 210, 70); }
    std::unique_ptr<Projectile> tryShoot() override;   // переопределяем: этот враг стреляет
    double dropChance() const override { return 0.20; }

protected:
    void think(double dt) override;

private:
    double m_rot = 0.0;        // угол вращения звезды
    double m_time = 0.0;       // для покачивания в сторону
    double m_shootCd = 0.8;    // перезарядка выстрела
    bool m_entered = false;    // уже зашла на игровое поле
};
