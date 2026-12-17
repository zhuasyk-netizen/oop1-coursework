#include "Weapons.h"
#include <QPolygonF>
#include <QRandomGenerator>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;

// Переходим в систему координат героя: начало в центре, ось X смотрит туда,
// куда направлена пушка. Так модель оружия рисуется "вправо", а поворот делает Qt.
void enterLocalSpace(QPainter& p, const QPointF& pos, double angle) {
    p.translate(pos);
    p.rotate(angle * 180.0 / kPi);
}
}

// ======================= Пистолет =======================

void Pistol::drawModel(QPainter& p, const QPointF& pos, double angle, double r) const {
    p.save();
    enterLocalSpace(p, pos, angle);
    p.setPen(QPen(QColor(25, 30, 40), 2));
    p.setBrush(QColor(205, 205, 212));
    p.drawRoundedRect(QRectF(r * 0.3, -3.5, (r + 12.0) - r * 0.3, 7.0), 2, 2);   // тонкий ствол
    p.restore();
}

std::vector<std::unique_ptr<Projectile>> Pistol::createShots(const QPointF& muzzle,
                                                             double angle) const {
    std::vector<std::unique_ptr<Projectile>> shots;
    const QPointF dir(std::cos(angle), std::sin(angle));
    shots.push_back(std::make_unique<Projectile>(muzzle, dir * 650.0, 20, true));
    return shots;
}

// ======================= Дробовик =======================

void Shotgun::drawModel(QPainter& p, const QPointF& pos, double angle, double r) const {
    p.save();
    enterLocalSpace(p, pos, angle);

    p.setPen(QPen(QColor(35, 25, 15), 2));
    p.setBrush(QColor(145, 92, 46));                                       // деревянное цевьё
    p.drawRoundedRect(QRectF(r * 0.3, -7.0, r * 0.7, 14.0), 3, 3);

    p.setPen(QPen(QColor(20, 20, 25), 2));
    p.setBrush(QColor(95, 100, 110));                                      // широкий ствол
    p.drawRoundedRect(QRectF(r * 0.9, -6.5, (r + 22.0) - r * 0.9, 13.0), 2, 2);

    p.setBrush(QColor(35, 35, 40));                                        // дульный срез
    p.drawRect(QRectF(r + 17.0, -7.5, 5.0, 15.0));
    p.restore();
}

std::vector<std::unique_ptr<Projectile>> Shotgun::createShots(const QPointF& muzzle,
                                                              double angle) const {
    std::vector<std::unique_ptr<Projectile>> shots;
    QRandomGenerator* rng = QRandomGenerator::global();
    constexpr int kPellets = 7;
    constexpr double kSpread = 0.22;   // радианы в каждую сторону от центра

    for (int i = 0; i < kPellets; ++i) {
        const double jitter = (rng->generateDouble() - 0.5) * 0.05;
        const double a = angle + ((i - kPellets / 2) / double(kPellets / 2)) * kSpread + jitter;
        const double speed = 560.0 + rng->generateDouble() * 80.0;
        auto pellet = std::make_unique<Projectile>(
            muzzle, QPointF(std::cos(a), std::sin(a)) * speed, 9, true);
        pellet->setSize(4.0);
        pellet->setLifetime(0.55);   // дробь летит недалеко
        pellet->setColor(QColor(255, 170, 60));
        shots.push_back(std::move(pellet));
    }
    return shots;
}

// ======================= Лазерная винтовка =======================

void LaserRifle::drawModel(QPainter& p, const QPointF& pos, double angle, double r) const {
    p.save();
    enterLocalSpace(p, pos, angle);

    // тёмный обтекаемый корпус, сужается к дулу
    QPolygonF body;
    body << QPointF(r * 0.3, -6.0) << QPointF(r + 8.0, -4.5) << QPointF(r + 20.0, -2.5)
         << QPointF(r + 20.0, 2.5) << QPointF(r + 8.0, 4.5) << QPointF(r * 0.3, 6.0);
    p.setPen(QPen(QColor(15, 25, 40), 2, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
    p.setBrush(QColor(45, 60, 85));
    p.drawPolygon(body);

    // светящаяся полоса вдоль корпуса
    p.setPen(QPen(QColor(90, 230, 255), 2.5, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(r * 0.6, 0.0), QPointF(r + 15.0, 0.0));

    // светящийся излучатель на конце
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(90, 230, 255, 110));
    p.drawEllipse(QPointF(r + 20.0, 0.0), 6.5, 6.5);
    p.setBrush(QColor(225, 250, 255));
    p.drawEllipse(QPointF(r + 20.0, 0.0), 2.8, 2.8);
    p.restore();
}

std::vector<std::unique_ptr<Projectile>> LaserRifle::createShots(const QPointF& muzzle,
                                                                 double angle) const {
    std::vector<std::unique_ptr<Projectile>> shots;
    const QPointF dir(std::cos(angle), std::sin(angle));
    auto beam = std::make_unique<Projectile>(muzzle, dir * 1100.0, 30, true);
    beam->setSize(7.0);
    beam->setLifetime(1.0);
    beam->setPiercing(true);
    beam->setColor(QColor(90, 230, 255));
    shots.push_back(std::move(beam));
    return shots;
}

// ======================= Плазменная пушка =======================

void PlasmaCannon::drawModel(QPainter& p, const QPointF& pos, double angle, double r) const {
    p.save();
    enterLocalSpace(p, pos, angle);

    // массивный корпус
    p.setPen(QPen(QColor(25, 15, 40), 2));
    p.setBrush(QColor(70, 50, 100));
    p.drawRoundedRect(QRectF(r * 0.3, -9.0, (r + 22.0) - r * 0.3, 18.0), 4, 4);

    // кольца-катушки
    p.setBrush(QColor(115, 85, 165));
    for (int i = 0; i < 3; ++i)
        p.drawRoundedRect(QRectF(r * 0.9 + i * 9.0, -11.0, 5.0, 22.0), 2, 2);

    // светящееся дуло
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(190, 110, 255, 120));
    p.drawEllipse(QPointF(r + 26.0, 0.0), 9.0, 9.0);
    p.setBrush(QColor(240, 215, 255));
    p.drawEllipse(QPointF(r + 26.0, 0.0), 4.0, 4.0);
    p.restore();
}

std::vector<std::unique_ptr<Projectile>> PlasmaCannon::createShots(const QPointF& muzzle,
                                                                   double angle) const {
    std::vector<std::unique_ptr<Projectile>> shots;
    const QPointF dir(std::cos(angle), std::sin(angle));
    auto shell = std::make_unique<Projectile>(muzzle, dir * 520.0, 45, true);
    shell->setSize(10.0);
    shell->setLifetime(1.1);
    shell->setColor(QColor(190, 110, 255));
    shell->setExplosive(100.0);          // радиус взрыва
    shots.push_back(std::move(shell));
    return shots;
}
