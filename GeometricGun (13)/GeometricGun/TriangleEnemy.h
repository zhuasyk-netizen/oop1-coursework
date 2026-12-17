#pragma once
#include "Enemy.h"

// Треугольник: быстрый, мало здоровья, бьёт в ближнем бою.
class TriangleEnemy : public Enemy {
public:
    explicit TriangleEnemy(const QPointF& pos);

    void draw(QPainter& p) const override;
    QColor effectColor() const override { return QColor(255, 120, 70); }

protected:
    void think(double dt) override;   // бежит прямо на игрока

private:
    double m_angle = 0.0;
};
