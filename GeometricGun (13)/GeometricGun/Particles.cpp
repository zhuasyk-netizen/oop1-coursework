#include "Particles.h"
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr size_t kMaxParticles = 500;   // чтобы эффекты не тормозили игру

double rnd() { return QRandomGenerator::global()->generateDouble(); }
}

void ParticleSystem::add(const Particle& particle) {
    if (m_items.size() < kMaxParticles)
        m_items.push_back(particle);
}

void ParticleSystem::burst(const QPointF& pos, const QColor& color, int count, double speed,
                           double size, double life) {
    for (int i = 0; i < count; ++i) {
        const double a = rnd() * 2.0 * kPi;
        const double sp = speed * (0.35 + 0.65 * rnd());
        const double l = life * (0.6 + 0.4 * rnd());
        add(Particle{pos, QPointF(std::cos(a), std::sin(a)) * sp, l, l,
                     size * (0.6 + 0.8 * rnd()), 2.5, color});
    }
}

void ParticleSystem::spray(const QPointF& pos, double angle, double spread, const QColor& color,
                           int count, double speed, double size, double life) {
    for (int i = 0; i < count; ++i) {
        const double a = angle + (rnd() - 0.5) * 2.0 * spread;
        const double sp = speed * (0.5 + 0.5 * rnd());
        const double l = life * (0.6 + 0.4 * rnd());
        add(Particle{pos, QPointF(std::cos(a), std::sin(a)) * sp, l, l,
                     size * (0.6 + 0.8 * rnd()), 4.0, color});
    }
}

void ParticleSystem::ring(const QPointF& pos, const QColor& color, int count, double speed,
                          double size, double life) {
    for (int i = 0; i < count; ++i) {
        const double a = i * 2.0 * kPi / count;
        const double l = life * (0.8 + 0.2 * rnd());
        add(Particle{pos, QPointF(std::cos(a), std::sin(a)) * speed, l, l, size, 3.0, color});
    }
}

void ParticleSystem::trail(const QPointF& pos, const QColor& color, double size, double life) {
    add(Particle{pos, QPointF(0, 0), life, life, size, 0.0, color});
}

void ParticleSystem::update(double dt) {
    for (Particle& q : m_items) {
        q.life -= dt;
        q.pos += q.vel * dt;
        q.vel *= std::max(0.0, 1.0 - q.drag * dt);
    }
    m_items.erase(std::remove_if(m_items.begin(), m_items.end(),
                                 [](const Particle& q) { return q.life <= 0.0; }),
                  m_items.end());
}

void ParticleSystem::draw(QPainter& p) const {
    p.save();
    p.setRenderHint(QPainter::Antialiasing, false);   // мелкие частицы без сглаживания: так быстрее
    p.setPen(Qt::NoPen);
    for (const Particle& q : m_items) {
        const double t = std::clamp(q.life / q.maxLife, 0.0, 1.0);
        QColor c = q.color;
        c.setAlpha(static_cast<int>(c.alpha() * t));
        p.setBrush(c);
        const double r = q.size * (0.35 + 0.65 * t);
        p.drawEllipse(q.pos, r, r);
    }
    p.restore();
}
