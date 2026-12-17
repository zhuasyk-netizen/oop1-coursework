#pragma once
#include <QRectF>
#include <memory>
#include <vector>
#include "Entity.h"
#include "Projectile.h"
#include "Weapon.h"

// Главный герой - круг с "пушкой", которая смотрит на курсор.
class Player : public Entity {
public:
    explicit Player(const QPointF& pos);

    void setMoveDirection(const QPointF& dir) { m_dir = dir; }
    void setAimTarget(const QPointF& target) { m_aim = target; }
    void setBounds(const QRectF& bounds) { m_bounds = bounds; }

    void update(double dt) override;
    void draw(QPainter& p) const override;

    // Выстрел из текущего оружия (пуль может быть несколько - дробовик)
    std::vector<std::unique_ptr<Projectile>> tryShoot();

    void setWeapon(std::unique_ptr<Weapon> weapon) { m_weapon = std::move(weapon); }
    const Weapon& weapon() const { return *m_weapon; }
    double aimAngle() const { return m_angle; }
    void reload() { m_weapon->startReload(); }

private:
    QPointF m_dir{0, 0};
    QPointF m_aim{0, 0};
    QRectF m_bounds;
    double m_angle = 0.0;
    std::unique_ptr<Weapon> m_weapon;
};
