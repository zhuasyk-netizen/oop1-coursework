#include "Entity.h"
#include <algorithm>

Entity::Entity(const QPointF& pos, double radius, double speed, int maxHp)
    : GameObject(pos, radius), m_speed(speed), m_maxHp(maxHp), m_hp(maxHp) {}

void Entity::takeDamage(int amount) {
    m_hp -= amount;
    if (m_hp <= 0) {
        m_hp = 0;
        kill();
    }
}

void Entity::heal(int amount) {
    if (!m_alive) return;
    m_hp = std::min(m_maxHp, m_hp + amount);
}
