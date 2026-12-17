#pragma once
#include <QColor>
#include <QPainter>
#include <QPointF>
#include <vector>

// Одна частица: искра, пыль, осколок. Летит, тормозит и тает.
struct Particle {
    QPointF pos;
    QPointF vel;
    double life;      // сколько ещё живёт (секунды)
    double maxLife;
    double size;
    double drag;      // торможение
    QColor color;
};

// Система частиц для эффектов: взрывы, искры, пыль, следы.
class ParticleSystem {
public:
    // во все стороны
    void burst(const QPointF& pos, const QColor& color, int count, double speed,
               double size, double life);
    // веером в одну сторону (вспышка у дула)
    void spray(const QPointF& pos, double angle, double spread, const QColor& color,
               int count, double speed, double size, double life);
    // ровное кольцо наружу (ударная волна, пыль от падения)
    void ring(const QPointF& pos, const QColor& color, int count, double speed,
              double size, double life);
    // неподвижная крупная частица: след от рывка
    void trail(const QPointF& pos, const QColor& color, double size, double life);

    void update(double dt);
    void draw(QPainter& p) const;
    void clear() { m_items.clear(); }

private:
    void add(const Particle& particle);
    std::vector<Particle> m_items;
};
