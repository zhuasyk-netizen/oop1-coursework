#pragma once
#include "GameObject.h"

// Живое существо: у него есть здоровье и скорость.
// От него наследуются Player и (дальше) все враги.
class Entity : public GameObject {
public:
    Entity(const QPointF& pos, double radius, double speed, int maxHp);

    int hp() const { return m_hp; }
    int maxHp() const { return m_maxHp; }

    // virtual: у врага со щитом получение урона будет отличаться
    virtual void takeDamage(int amount);
    void heal(int amount);   // восстановить здоровье (не выше максимума)

protected:
    double m_speed;
    int m_maxHp;
    int m_hp;
};
