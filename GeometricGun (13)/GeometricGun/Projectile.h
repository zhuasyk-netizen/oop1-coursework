#pragma once
#include <QColor>
#include <vector>
#include "GameObject.h"

// Пуля. Летит по прямой и исчезает через время жизни.
// Разное оружие настраивает пулю: размер, цвет, дальность, "пробивание", взрыв.
class Projectile : public GameObject {
public:
    Projectile(const QPointF& pos, const QPointF& velocity, int damage, bool fromPlayer);

    void update(double dt) override;
    void draw(QPainter& p) const override;

    int damage() const { return m_damage; }
    bool fromPlayer() const { return m_fromPlayer; }

    // настройка вида и свойств пули
    void setLifetime(double seconds) { m_life = seconds; }   // дальность полёта
    void setSize(double radius) { m_radius = radius; }
    void setColor(const QColor& color) { m_color = color; }
    void setPiercing(bool on) { m_piercing = on; }           // пробивает врагов насквозь

    bool isPiercing() const { return m_piercing; }
    bool alreadyHit(const void* target) const;               // уже била эту цель?
    void markHit(const void* target) { m_hit.push_back(target); }

    // взрывной снаряд (плазма): при попадании или в конце полёта взрывается по площади
    void setExplosive(double radius) { m_explosionRadius = radius; }
    bool isExplosive() const { return m_explosionRadius > 0.0; }
    double explosionRadius() const { return m_explosionRadius; }
    bool takeExplosion() {                                   // true только один раз
        if (!isExplosive() || m_exploded) return false;
        m_exploded = true;
        return true;
    }
    bool expired() const { return m_life <= 0.0; }           // время полёта вышло

private:
    QPointF m_vel;
    int m_damage;
    bool m_fromPlayer;
    double m_life = 2.0;   // секунд
    bool m_piercing = false;
    double m_explosionRadius = 0.0;
    bool m_exploded = false;
    QColor m_color;
    std::vector<const void*> m_hit;
};
