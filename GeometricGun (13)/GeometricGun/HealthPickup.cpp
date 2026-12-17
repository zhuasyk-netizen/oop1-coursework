#include "HealthPickup.h"
#include <cmath>

void HealthPickup::update(double dt) {
    m_time += dt;
    m_life -= dt;
    if (m_life <= 0.0)
        kill();
}

void HealthPickup::draw(QPainter& p) const {
    // последние 3 секунды мигает - скоро исчезнет
    if (m_life < 3.0 && static_cast<int>(m_life * 6.0) % 2 == 0)
        return;

    const double pulse = 1.0 + 0.08 * std::sin(m_time * 5.0);
    const double r = m_radius * pulse;

    p.setPen(QPen(QColor(10, 60, 20), 3));
    p.setBrush(QColor(60, 210, 90));
    p.drawEllipse(m_pos, r, r);

    // белый крест
    p.setPen(Qt::NoPen);
    p.setBrush(Qt::white);
    p.drawRoundedRect(QRectF(m_pos.x() - 3, m_pos.y() - 8, 6, 16), 2, 2);
    p.drawRoundedRect(QRectF(m_pos.x() - 8, m_pos.y() - 3, 16, 6), 2, 2);
}
