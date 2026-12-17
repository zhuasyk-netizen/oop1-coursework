#pragma once
#include <QColor>
#include <QRectF>
#include <memory>
#include "EnemyActions.h"
#include "Projectile.h"
#include "Entity.h"

// Базовый класс всех врагов (треугольник, квадрат, пятиугольник, босс).
// Паттерн "Шаблонный метод": update() делает общую для всех работу
// (перезарядка удара, вспышка при попадании), а само поведение врага
// задаёт наследник в методе think().
class Enemy : public Entity {
public:
    Enemy(const QPointF& pos, double radius, double speed, int maxHp,
          int scoreValue, int contactDamage, double attackDelay);

    void setTarget(const QPointF& target) { m_target = target; }
    void setArena(const QRectF& arena) { m_arena = arena; }   // границы игрового поля
    int scoreValue() const { return m_scoreValue; }
    // Шанс, что после смерти врага выпадет аптечка (0..1)
    virtual double dropChance() const { return 0.10; }
    // Цвет искр и осколков, когда враг гибнет
    virtual QColor effectColor() const { return QColor(255, 200, 120); }

    void update(double dt) override;
    void takeDamage(int amount) override;

    // Удар в ближнем бою: возвращает урон, если удар готов, иначе 0
    int tryAttack();

    // Выстрел врага: по умолчанию враги не стреляют (nullptr). Стрелки переопределяют.
    virtual std::unique_ptr<Projectile> tryShoot() { return nullptr; }

    // Сложные действия (кольцо пуль, лучи, призыв помощников): по умолчанию нет.
    virtual void collectActions(EnemyActions& /*out*/) {}

    // Блокирует ли враг пулю, прилетевшую из точки from (щит). По умолчанию - нет.
    virtual bool blocksShot(const QPointF& /*from*/) { return false; }

protected:
    virtual void think(double dt) = 0;          // поведение конкретного врага
    QColor tint(const QColor& c) const;         // светлее на миг после попадания

    QPointF m_target{0, 0};
    QRectF m_arena;
    int m_scoreValue;
    int m_contactDamage;
    double m_attackDelay;
    double m_attackCd = 0.0;
    double m_hitFlash = 0.0;
};
