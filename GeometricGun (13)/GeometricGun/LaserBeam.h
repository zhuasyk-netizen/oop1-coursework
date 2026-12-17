#pragma once
#include "GameObject.h"

// Лазерный луч босса. Сначала тонкая красная линия-предупреждение,
// потом короткая мощная вспышка, которая наносит урон тому, кто на линии.
class LaserBeam : public GameObject {
public:
    LaserBeam(const QPointF& origin, double angle, double telegraphTime,
              double activeTime, int damage);

    void update(double dt) override;
    void draw(QPainter& p) const override;

    bool isActive() const { return m_age >= m_telegraph && m_age < m_telegraph + m_active; }
    bool hits(const GameObject& target) const;   // задевает ли луч объект (когда активен)

    int damage() const { return m_damage; }
    bool alreadyHit() const { return m_hit; }    // урон наносится один раз за вспышку
    void markHit() { m_hit = true; }
    bool consumeActivation() {                   // true один раз, когда луч стал опасным
        if (!m_reported && isActive()) {
            m_reported = true;
            return true;
        }
        return false;
    }

private:
    double m_angle;
    double m_telegraph;
    double m_active;
    int m_damage;
    double m_age = 0.0;
    bool m_hit = false;
    bool m_reported = false;
};
