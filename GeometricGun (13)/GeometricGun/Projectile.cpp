#include "Projectile.h"
#include <algorithm>
#include <cmath>

Projectile::Projectile(const QPointF& pos, const QPointF& velocity, int damage, bool fromPlayer)
    : GameObject(pos, 5.0), m_vel(velocity), m_damage(damage), m_fromPlayer(fromPlayer),
      m_color(fromPlayer ? QColor(255, 230, 90) : QColor(255, 90, 90)) {}

void Projectile::update(double dt) {
    m_pos += m_vel * dt;
    m_life -= dt;
    if (m_life <= 0.0)
        kill();
}

bool Projectile::alreadyHit(const void* target) const {
    return std::find(m_hit.begin(), m_hit.end(), target) != m_hit.end();
}

void Projectile::draw(QPainter& p) const {
    if (isExplosive()) {
        // плазменный шар: свечение, ядро, светлая сердцевина
        QColor glow = m_color;
        glow.setAlpha(90);
        p.setPen(Qt::NoPen);
        p.setBrush(glow);
        p.drawEllipse(m_pos, m_radius * 1.9, m_radius * 1.9);
        p.setBrush(m_color);
        p.drawEllipse(m_pos, m_radius, m_radius);
        p.setBrush(QColor(245, 225, 255));
        p.drawEllipse(m_pos, m_radius * 0.45, m_radius * 0.45);
        return;
    }
    if (m_piercing) {
        // пробивающий выстрел рисуем как светящийся луч-штрих
        const double len = std::hypot(m_vel.x(), m_vel.y());
        if (len > 0.0) {
            const QPointF dir(m_vel.x() / len, m_vel.y() / len);
            const QPointF tail = m_pos - dir * 26.0;
            QColor glow = m_color;
            glow.setAlpha(90);
            p.setPen(QPen(glow, 11, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(tail, m_pos);
            p.setPen(QPen(QColor(255, 255, 255), 3, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(tail, m_pos);
        }
        return;
    }
    // обычная пуля: светящийся хвост за ней и круглая головка
    const double len = std::hypot(m_vel.x(), m_vel.y());
    if (len > 0.0) {
        const QPointF dir(m_vel.x() / len, m_vel.y() / len);
        QColor tail = m_color;
        tail.setAlpha(110);
        p.setPen(QPen(tail, m_radius * 1.4, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(m_pos - dir * (len * 0.025), m_pos);
    }
    p.setPen(Qt::NoPen);
    p.setBrush(m_color);
    p.drawEllipse(m_pos, m_radius, m_radius);
}
