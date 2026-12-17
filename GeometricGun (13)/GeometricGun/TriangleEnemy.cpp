#include "TriangleEnemy.h"
#include <QPolygonF>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
}

// радиус 17, скорость 190, здоровье 30, 10 очков, удар 10 урона раз в 0.6 с
TriangleEnemy::TriangleEnemy(const QPointF& pos)
    : Enemy(pos, 17.0, 190.0, 30, 10, 10, 0.6) {}

void TriangleEnemy::think(double dt) {
    const double dx = m_target.x() - m_pos.x();
    const double dy = m_target.y() - m_pos.y();
    const double dist = std::hypot(dx, dy);
    if (dist > 1.0) {
        m_angle = std::atan2(dy, dx);
        m_pos += QPointF(dx / dist, dy / dist) * m_speed * dt;
    }
}

void TriangleEnemy::draw(QPainter& p) const {
    // равносторонний треугольник, вершина смотрит на игрока
    QPolygonF poly;
    for (int i = 0; i < 3; ++i) {
        const double a = m_angle + i * 2.0 * kPi / 3.0;
        poly << QPointF(m_pos.x() + std::cos(a) * m_radius * 1.2,
                        m_pos.y() + std::sin(a) * m_radius * 1.2);
    }
    p.setPen(QPen(QColor(60, 15, 10), 3, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
    p.setBrush(tint(QColor(255, 120, 70)));
    p.drawPolygon(poly);
}
