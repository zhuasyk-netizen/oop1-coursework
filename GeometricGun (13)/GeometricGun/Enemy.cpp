#include "Enemy.h"
#include <algorithm>

Enemy::Enemy(const QPointF& pos, double radius, double speed, int maxHp,
             int scoreValue, int contactDamage, double attackDelay)
    : Entity(pos, radius, speed, maxHp),
      m_scoreValue(scoreValue),
      m_contactDamage(contactDamage),
      m_attackDelay(attackDelay) {}

void Enemy::update(double dt) {
    m_attackCd = std::max(0.0, m_attackCd - dt);
    m_hitFlash = std::max(0.0, m_hitFlash - dt);
    think(dt);
}

void Enemy::takeDamage(int amount) {
    m_hitFlash = 0.08;
    Entity::takeDamage(amount);
}

int Enemy::tryAttack() {
    if (m_attackCd > 0.0)
        return 0;
    m_attackCd = m_attackDelay;
    return m_contactDamage;
}

QColor Enemy::tint(const QColor& c) const {
    return m_hitFlash > 0.0 ? c.lighter(180) : c;
}
