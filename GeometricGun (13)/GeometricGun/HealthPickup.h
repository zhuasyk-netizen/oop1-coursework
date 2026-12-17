#pragma once
#include "GameObject.h"

// Аптечка: иногда выпадает из убитого врага. Лежит несколько секунд и исчезает.
class HealthPickup : public GameObject {
public:
    explicit HealthPickup(const QPointF& pos) : GameObject(pos, 14.0) {}

    void update(double dt) override;
    void draw(QPainter& p) const override;

    int healAmount() const { return 20; }

private:
    double m_life = 10.0;   // секунд на земле
    double m_time = 0.0;
};
