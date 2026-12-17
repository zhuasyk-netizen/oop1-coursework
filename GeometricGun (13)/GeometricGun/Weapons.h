#pragma once
#include "Weapon.h"

// Пистолет: медленный, точный; тонкий ствол. Магазин 10.
class Pistol : public Weapon {
public:
    Pistol() : Weapon("Пистолет", 0.35, 10, 1.2) {}

    double muzzleDistance(double playerRadius) const override { return playerRadius + 12.0; }
    void drawModel(QPainter& p, const QPointF& pos, double angle, double playerRadius) const override;

protected:
    std::vector<std::unique_ptr<Projectile>> createShots(const QPointF& muzzle,
                                                         double angle) const override;
};

// Дробовик: очень медленный, веер из 7 дробинок, бьёт на близкой дистанции.
// Широкий ствол с деревянным цевьём. Магазин 4.
class Shotgun : public Weapon {
public:
    Shotgun() : Weapon("Дробовик", 1.0, 4, 2.2) {}

    double muzzleDistance(double playerRadius) const override { return playerRadius + 22.0; }
    void drawModel(QPainter& p, const QPointF& pos, double angle, double playerRadius) const override;

protected:
    std::vector<std::unique_ptr<Projectile>> createShots(const QPointF& muzzle,
                                                         double angle) const override;
};

// Лазерная винтовка: мощный луч, пробивает врагов насквозь (но щит его останавливает).
// Современный вид со светящейся полосой. Магазин 8.
class LaserRifle : public Weapon {
public:
    LaserRifle() : Weapon("Лазерная винтовка", 0.5, 8, 1.8) {}

    double muzzleDistance(double playerRadius) const override { return playerRadius + 20.0; }
    void drawModel(QPainter& p, const QPointF& pos, double angle, double playerRadius) const override;

protected:
    std::vector<std::unique_ptr<Projectile>> createShots(const QPointF& muzzle,
                                                         double angle) const override;
};

// Плазменная пушка (супероружие против босса): медленный тяжёлый шар,
// который взрывается и наносит урон по площади. Магазин 5.
class PlasmaCannon : public Weapon {
public:
    PlasmaCannon() : Weapon("Плазменная пушка", 0.9, 5, 2.2) {}

    double muzzleDistance(double playerRadius) const override { return playerRadius + 26.0; }
    void drawModel(QPainter& p, const QPointF& pos, double angle, double playerRadius) const override;

protected:
    std::vector<std::unique_ptr<Projectile>> createShots(const QPointF& muzzle,
                                                         double angle) const override;
};
