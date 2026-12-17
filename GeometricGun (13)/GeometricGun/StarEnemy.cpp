#include "StarEnemy.h"
#include <QPolygonF>
#include <algorithm>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kKeepFar = 340.0;       // дальше этого расстояния звезда подходит ближе
constexpr double kKeepNear = 230.0;      // ближе этого - отступает
constexpr double kShootDelay = 0.5;      // секунд между выстрелами
constexpr double kBulletSpeed = 300.0;
constexpr int kBulletDamage = 6;
}

// радиус 20, скорость 110, здоровье 40, 25 очков, касание 8 урона
StarEnemy::StarEnemy(const QPointF& pos)
    : Enemy(pos, 20.0, 110.0, 40, 25, 8, 0.8),
      m_time(std::fmod(pos.x() + pos.y(), 6.28)) {}   // у каждой звезды своя фаза покачивания

void StarEnemy::think(double dt) {
    m_rot += 1.2 * dt;
    m_time += dt;
    m_shootCd = std::max(0.0, m_shootCd - dt);

    const double dx = m_target.x() - m_pos.x();
    const double dy = m_target.y() - m_pos.y();
    const double dist = std::hypot(dx, dy);
    if (dist > 1.0) {
        const QPointF toPlayer(dx / dist, dy / dist);
        const QPointF side(-toPlayer.y(), toPlayer.x());

        double forward = 0.0;                    // держим дистанцию
        if (dist > kKeepFar) forward = 1.0;
        else if (dist < kKeepNear) forward = -1.0;

        const double strafe = std::sin(m_time * 1.5) * 0.6;   // покачивание в сторону
        m_pos += (toPlayer * forward + side * strafe) * m_speed * dt;
    }

    // зашла на поле - дальше с него не выходит
    if (m_arena.contains(m_pos))
        m_entered = true;
    if (m_entered && m_arena.width() > 2 * m_radius && m_arena.height() > 2 * m_radius) {
        m_pos.setX(std::clamp(m_pos.x(), m_arena.left() + m_radius, m_arena.right() - m_radius));
        m_pos.setY(std::clamp(m_pos.y(), m_arena.top() + m_radius, m_arena.bottom() - m_radius));
    }
}

std::unique_ptr<Projectile> StarEnemy::tryShoot() {
    // за пределами экрана не стреляет, пока не перезарядилась - тоже
    if (m_shootCd > 0.0 || !m_arena.contains(m_pos))
        return nullptr;

    const double dx = m_target.x() - m_pos.x();
    const double dy = m_target.y() - m_pos.y();
    const double dist = std::hypot(dx, dy);
    if (dist < 1.0)
        return nullptr;

    m_shootCd = kShootDelay;
    const QPointF dir(dx / dist, dy / dist);
    return std::make_unique<Projectile>(m_pos + dir * (m_radius + 8.0), dir * kBulletSpeed,
                                        kBulletDamage, false);
}

void StarEnemy::draw(QPainter& p) const {
    // пятиконечная звезда: 10 вершин, внешние и внутренние по очереди
    const double outer = m_radius * 1.25;
    const double inner = outer * 0.45;
    QPolygonF poly;
    for (int i = 0; i < 10; ++i) {
        const double a = m_rot - kPi / 2.0 + i * kPi / 5.0;
        const double r = (i % 2 == 0) ? outer : inner;
        poly << QPointF(m_pos.x() + std::cos(a) * r, m_pos.y() + std::sin(a) * r);
    }
    p.setPen(QPen(QColor(90, 60, 10), 3, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
    p.setBrush(tint(QColor(255, 210, 70)));
    p.drawPolygon(poly);
}
