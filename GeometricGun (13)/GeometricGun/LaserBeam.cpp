#include "LaserBeam.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr double kHalfWidth = 14.0;
constexpr double kLength = 2200.0;
constexpr double kFade = 0.15;
}

LaserBeam::LaserBeam(const QPointF& origin, double angle, double telegraphTime,
                     double activeTime, int damage)
    : GameObject(origin, 0.0), m_angle(angle), m_telegraph(telegraphTime),
      m_active(activeTime), m_damage(damage) {}

void LaserBeam::update(double dt) {
    m_age += dt;
    if (m_age > m_telegraph + m_active + kFade)
        kill();
}

bool LaserBeam::hits(const GameObject& target) const {
    if (!isActive())
        return false;
    const QPointF v = target.pos() - m_pos;
    const double dx = std::cos(m_angle);
    const double dy = std::sin(m_angle);
    const double along = v.x() * dx + v.y() * dy;
    if (along < 0.0)
        return false;                                   // позади босса
    const double across = std::abs(v.x() * dy - v.y() * dx);
    return across <= kHalfWidth + target.radius();
}

void LaserBeam::draw(QPainter& p) const {
    const QPointF dir(std::cos(m_angle), std::sin(m_angle));
    const QPointF end = m_pos + dir * kLength;

    if (m_age < m_telegraph) {
        // предупреждение: линия становится ярче и толще
        const double t = m_age / m_telegraph;
        p.setPen(QPen(QColor(255, 60, 60, static_cast<int>(70 + 140 * t)), 2.0 + 3.0 * t,
                      Qt::SolidLine, Qt::RoundCap));
        p.drawLine(m_pos, end);
        return;
    }

    const double over = m_age - (m_telegraph + m_active);
    const double a = over > 0.0 ? std::max(0.0, 1.0 - over / kFade) : 1.0;
    p.setPen(QPen(QColor(255, 80, 80, static_cast<int>(110 * a)), kHalfWidth * 3.0,
                  Qt::SolidLine, Qt::RoundCap));
    p.drawLine(m_pos, end);
    p.setPen(QPen(QColor(255, 235, 235, static_cast<int>(255 * a)), kHalfWidth * 0.9,
                  Qt::SolidLine, Qt::RoundCap));
    p.drawLine(m_pos, end);
}
