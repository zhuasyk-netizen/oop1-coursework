#pragma once
#include <QColor>
#include "GameObject.h"

// Визуальный эффект взрыва: расширяющееся светящееся кольцо.
// Урон наносит не он, а GameWidget::explode() в момент создания.
class Explosion : public GameObject {
public:
    Explosion(const QPointF& pos, double maxRadius, const QColor& color, double duration = 0.4);

    void update(double dt) override;
    void draw(QPainter& p) const override;

private:
    double m_maxRadius;
    QColor m_color;
    double m_duration;
    double m_age = 0.0;
};
