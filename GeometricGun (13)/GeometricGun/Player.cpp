#include "Player.h"
#include <algorithm>
#include <cmath>
#include "Weapons.h"

Player::Player(const QPointF& pos)
    : Entity(pos, 22.0, 260.0, 100), m_weapon(std::make_unique<Pistol>()) {}

void Player::update(double dt) {
    m_weapon->update(dt);

    // движение (по диагонали не быстрее, поэтому нормализуем)
    const double len = std::hypot(m_dir.x(), m_dir.y());
    if (len > 0.0) {
        const QPointF d = m_dir / len;
        m_pos += d * m_speed * dt;
    }

    // не выходим за границы поля
    if (m_bounds.width() > 2 * m_radius && m_bounds.height() > 2 * m_radius) {
        m_pos.setX(std::clamp(m_pos.x(), m_bounds.left() + m_radius, m_bounds.right() - m_radius));
        m_pos.setY(std::clamp(m_pos.y(), m_bounds.top() + m_radius, m_bounds.bottom() - m_radius));
    }

    // поворот к курсору
    m_angle = std::atan2(m_aim.y() - m_pos.y(), m_aim.x() - m_pos.x());
}

void Player::draw(QPainter& p) const {
    // оружие рисует себя само (у пистолета, дробовика и лазера разный вид)
    m_weapon->drawModel(p, m_pos, m_angle, m_radius);

    // тело
    p.setPen(QPen(QColor(20, 40, 60), 3));
    p.setBrush(QColor(80, 200, 255));
    p.drawEllipse(m_pos, m_radius, m_radius);
}

std::vector<std::unique_ptr<Projectile>> Player::tryShoot() {
    const QPointF dir(std::cos(m_angle), std::sin(m_angle));
    const QPointF muzzle = m_pos + dir * m_weapon->muzzleDistance(m_radius);
    return m_weapon->tryFire(muzzle, m_angle);
}
