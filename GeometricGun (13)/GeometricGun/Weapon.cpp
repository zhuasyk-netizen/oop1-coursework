#include "Weapon.h"
#include <algorithm>

Weapon::Weapon(const QString& name, double fireDelay, int magazineSize, double reloadTime)
    : m_name(name), m_fireDelay(fireDelay), m_magazine(magazineSize),
      m_reloadTime(reloadTime), m_ammo(magazineSize) {}

void Weapon::update(double dt) {
    m_cooldown = std::max(0.0, m_cooldown - dt);
    if (m_reloading) {
        m_reloadLeft -= dt;
        if (m_reloadLeft <= 0.0) {
            m_reloading = false;
            m_ammo = m_magazine;
        }
    }
}

std::vector<std::unique_ptr<Projectile>> Weapon::tryFire(const QPointF& muzzle, double angle) {
    if (m_reloading || m_cooldown > 0.0)
        return {};
    if (m_ammo <= 0) {
        startReload();
        return {};
    }

    --m_ammo;
    m_cooldown = m_fireDelay;
    auto shots = createShots(muzzle, angle);
    if (m_ammo == 0)
        startReload();   // магазин опустел - перезаряжаемся сами
    return shots;
}

void Weapon::startReload() {
    if (m_reloading || m_ammo == m_magazine)
        return;
    m_reloading = true;
    m_reloadLeft = m_reloadTime;
}

double Weapon::reloadProgress() const {
    if (!m_reloading)
        return 1.0;
    return 1.0 - std::clamp(m_reloadLeft / m_reloadTime, 0.0, 1.0);
}
