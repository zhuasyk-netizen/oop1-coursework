#pragma once
#include <QPainter>
#include <QPointF>
#include <QString>
#include <memory>
#include <vector>
#include "Projectile.h"

// Абстрактное оружие: магазин, перезарядка, задержка между выстрелами.
// Паттерн "Шаблонный метод": tryFire() следит за патронами и перезарядкой,
// а как именно вылетают пули - решает наследник в createShots().
class Weapon {
public:
    Weapon(const QString& name, double fireDelay, int magazineSize, double reloadTime);
    virtual ~Weapon() = default;

    void update(double dt);

    // Выстрел: вернёт пули или пустой список (перезарядка / ещё не готово)
    std::vector<std::unique_ptr<Projectile>> tryFire(const QPointF& muzzle, double angle);

    void startReload();   // ручная перезарядка (клавиша R)

    // Как оружие выглядит в руках героя и откуда вылетают пули.
    // Каждое оружие рисует себя само (полиморфизм).
    virtual double muzzleDistance(double playerRadius) const = 0;
    virtual void drawModel(QPainter& p, const QPointF& pos, double angle,
                           double playerRadius) const = 0;

    const QString& name() const { return m_name; }
    int ammo() const { return m_ammo; }
    int magazineSize() const { return m_magazine; }
    bool isReloading() const { return m_reloading; }
    double reloadProgress() const;   // 0..1

protected:
    virtual std::vector<std::unique_ptr<Projectile>> createShots(const QPointF& muzzle,
                                                                 double angle) const = 0;

private:
    QString m_name;
    double m_fireDelay;
    int m_magazine;
    double m_reloadTime;

    int m_ammo;
    double m_cooldown = 0.0;
    double m_reloadLeft = 0.0;
    bool m_reloading = false;
};
