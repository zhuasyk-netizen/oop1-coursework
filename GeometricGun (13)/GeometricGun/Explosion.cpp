#include "Explosion.h"
#include <QRadialGradient>
#include <algorithm>
#include <cmath>

Explosion::Explosion(const QPointF& pos, double maxRadius, const QColor& color, double duration)
    : GameObject(pos, 0.0), m_maxRadius(maxRadius), m_color(color), m_duration(duration) {}

void Explosion::update(double dt) {
    m_age += dt;
    if (m_age >= m_duration)
        kill();
}

void Explosion::draw(QPainter& p) const {
    const double t = std::min(1.0, m_age / m_duration);
    const double r = m_maxRadius * (1.0 - std::pow(1.0 - t, 2.0));   // быстро растёт, потом замедляется
    const double a = 1.0 - t;
    if (r < 1.0)
        return;

    // светящийся шар
    QColor mid = m_color;
    mid.setAlpha(static_cast<int>(150 * a));
    QColor outer = m_color;
    outer.setAlpha(0);
    QRadialGradient g(m_pos, r);
    g.setColorAt(0.0, QColor(255, 255, 255, static_cast<int>(220 * a)));
    g.setColorAt(0.55, mid);
    g.setColorAt(1.0, outer);
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawEllipse(m_pos, r, r);

    // яркая вспышка в самом начале
    if (t < 0.25) {
        const double flash = 1.0 - t / 0.25;
        p.setBrush(QColor(255, 255, 255, static_cast<int>(200 * flash)));
        p.drawEllipse(m_pos, m_maxRadius * 0.35, m_maxRadius * 0.35);
    }

    // главное кольцо ударной волны
    QColor ring = m_color.lighter(150);
    ring.setAlpha(static_cast<int>(255 * a));
    p.setPen(QPen(ring, 4.0 * a + 1.0));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(m_pos, r, r);

    // второе, более тонкое кольцо следует чуть позади
    const double t2 = std::clamp((m_age - 0.08) / m_duration, 0.0, 1.0);
    const double r2 = m_maxRadius * 0.8 * (1.0 - std::pow(1.0 - t2, 2.0));
    if (r2 > 1.0) {
        QColor ring2 = m_color;
        ring2.setAlpha(static_cast<int>(160 * (1.0 - t2)));
        p.setPen(QPen(ring2, 2.0));
        p.drawEllipse(m_pos, r2, r2);
    }
}
