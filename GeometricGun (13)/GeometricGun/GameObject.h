#pragma once
#include <QPainter>
#include <QPointF>

// Абстрактный базовый класс для ВСЕХ объектов игры.
// Любой объект умеет обновляться (update) и рисоваться (draw),
// но КАК именно - решает наследник (полиморфизм).
class GameObject {
public:
    GameObject(const QPointF& pos, double radius)
        : m_pos(pos), m_radius(radius) {}
    virtual ~GameObject() = default;

    virtual void update(double dt) = 0;          // dt - секунды с прошлого кадра
    virtual void draw(QPainter& p) const = 0;

    QPointF pos() const { return m_pos; }
    double radius() const { return m_radius; }
    bool isAlive() const { return m_alive; }
    void kill() { m_alive = false; }
    void move(const QPointF& delta) { m_pos += delta; }   // сдвинуть объект

    // Столкновение двух объектов как кругов
    bool collidesWith(const GameObject& other) const {
        const QPointF d = m_pos - other.m_pos;
        const double r = m_radius + other.m_radius;
        return d.x() * d.x() + d.y() * d.y() <= r * r;
    }

protected:
    QPointF m_pos;
    double m_radius;
    bool m_alive = true;
};
