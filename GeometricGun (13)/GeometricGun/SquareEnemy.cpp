#include "SquareEnemy.h"
#include <QPolygonF>
#include <algorithm>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kTurnSpeed = 0.75;      // рад/с: поворачивается очень медленно, его легко обойти
constexpr double kShieldHalfDeg = 65.0;  // щит закрывает дугу 130 градусов спереди

// приводит угол к диапазону [-pi, pi]
double normalizeAngle(double a) {
    while (a > kPi) a -= 2.0 * kPi;
    while (a < -kPi) a += 2.0 * kPi;
    return a;
}
}

// радиус 24, скорость 80, здоровье 100, 30 очков, удар 20 урона раз в секунду
SquareEnemy::SquareEnemy(const QPointF& pos)
    : Enemy(pos, 24.0, 80.0, 100, 30, 20, 1.0) {}

void SquareEnemy::think(double dt) {
    m_shieldFlash = std::max(0.0, m_shieldFlash - dt);

    const double dx = m_target.x() - m_pos.x();
    const double dy = m_target.y() - m_pos.y();
    const double wanted = std::atan2(dy, dx);

    if (!m_hasFacing) {          // сразу после появления смотрит на игрока
        m_facing = wanted;
        m_hasFacing = true;
    }

    // плавный поворот к игроку
    const double diff = normalizeAngle(wanted - m_facing);
    const double step = std::clamp(diff, -kTurnSpeed * dt, kTurnSpeed * dt);
    m_facing = normalizeAngle(m_facing + step);

    // идёт вперёд туда, куда смотрит
    m_pos += QPointF(std::cos(m_facing), std::sin(m_facing)) * m_speed * dt;
}

bool SquareEnemy::blocksShot(const QPointF& from) {
    const double a = std::atan2(from.y() - m_pos.y(), from.x() - m_pos.x());
    const double diff = normalizeAngle(a - m_facing);
    if (std::abs(diff) <= kShieldHalfDeg * kPi / 180.0) {
        m_shieldFlash = 0.1;
        return true;
    }
    return false;
}

void SquareEnemy::draw(QPainter& p) const {
    // корпус: квадрат, плоская сторона смотрит на игрока
    QPolygonF poly;
    for (int i = 0; i < 4; ++i) {
        const double a = m_facing + kPi / 4.0 + i * kPi / 2.0;
        poly << QPointF(m_pos.x() + std::cos(a) * m_radius * 1.15,
                        m_pos.y() + std::sin(a) * m_radius * 1.15);
    }
    p.setPen(QPen(QColor(35, 25, 60), 3, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
    p.setBrush(tint(QColor(170, 110, 230)));
    p.drawPolygon(poly);

    // щит: дуга спереди (в Qt углы дуги считаются против часовой стрелки, поэтому минус)
    const double deg = m_facing * 180.0 / kPi;
    const double r = m_radius + 9.0;
    const QColor shield = m_shieldFlash > 0.0 ? QColor(255, 255, 255) : QColor(110, 200, 255);
    p.setPen(QPen(shield, 7, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    p.drawArc(QRectF(m_pos.x() - r, m_pos.y() - r, 2 * r, 2 * r),
              static_cast<int>((-deg - kShieldHalfDeg) * 16),
              static_cast<int>(2 * kShieldHalfDeg * 16));
}
