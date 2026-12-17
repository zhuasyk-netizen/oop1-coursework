#include "BossEnemy.h"
#include <QPolygonF>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRestY = 190.0;     // куда спускается
constexpr double kEnterTime = 3.0;   // сколько длится спуск
constexpr double kFallAnim = 0.6;
constexpr double kRiseTime = 1.6;
constexpr double kWalkSpeed = 45.0;
constexpr double kDashSpeed = 720.0;

// случайная точка за краем игрового поля
QPointF randomEdgePoint(const QRectF& arena) {
    QRandomGenerator* rng = QRandomGenerator::global();
    const int w = std::max(static_cast<int>(arena.width()), 100);
    const int h = std::max(static_cast<int>(arena.height()), 100);
    const double m = 40.0;
    switch (rng->bounded(4)) {
    case 0:  return QPointF(arena.left() + rng->bounded(w), arena.top() - m);
    case 1:  return QPointF(arena.left() + rng->bounded(w), arena.bottom() + m);
    case 2:  return QPointF(arena.left() - m, arena.top() + rng->bounded(h));
    default: return QPointF(arena.right() + m, arena.top() + rng->bounded(h));
    }
}
}

// радиус 70, здоровье 1000, 500 очков
BossEnemy::BossEnemy(const QPointF& startPos)
    : Enemy(startPos, 70.0, kWalkSpeed, 1000, 500, 22, 1.0), m_startY(startPos.y()) {
    m_contactDamage = 0;   // пока спускается - не бьёт
}

bool BossEnemy::isCharging() const {
    switch (m_state) {
    case State::DashWindup: return true;
    case State::Ring:       return m_ringIndex == 0 && m_ringsLeft > 0;
    case State::Lasers:     return m_stateTime < (m_phase2 ? 0.8 : 1.0);
    case State::Summon:     return !m_summoned;
    default:                return false;
    }
}

void BossEnemy::takeDamage(int amount) {
    // пока спускается, лежит или встаёт - неуязвим
    if (m_state == State::Entering || m_state == State::Falling || m_state == State::Rising)
        return;

    Enemy::takeDamage(amount);

    // на половине здоровья - падает
    if (isAlive() && !m_phase2Started && m_hp <= m_maxHp / 2) {
        m_phase2Started = true;
        enterState(State::Falling);
    }
}

void BossEnemy::enterState(State s) {
    m_state = s;
    m_stateTime = 0.0;

    // урон при касании зависит от состояния
    switch (s) {
    case State::Entering:
    case State::Falling:
    case State::Rising:  m_contactDamage = 0; break;
    case State::Dashing: m_contactDamage = m_phase2 ? 40 : 32; break;
    default:             m_contactDamage = m_phase2 ? 28 : 22; break;
    }

    switch (s) {
    case State::Dashing:
        m_pending.sounds.push_back(Sound::BossDash);
        break;
    case State::Ring:
        m_ringsLeft = m_phase2 ? 3 : 2;
        m_ringIndex = 0;
        m_ringTimer = 0.6;        // сначала короткая подготовка
        break;
    case State::Lasers:
        spawnLasers();
        break;
    case State::Summon:
        m_summoned = false;
        break;
    case State::Spiral:
        m_spiralTimer = 0.0;
        break;
    case State::Falling:
        m_shake = 0.9;
        summonWave();             // подкрепление: треугольники, звёзды, квадраты
        break;
    case State::Rising:
        m_phase2 = true;          // стал злее
        break;
    default:
        break;
    }
}

void BossEnemy::toIdle(double cooldown) {
    enterState(State::Idle);
    m_cooldown = cooldown;
}

void BossEnemy::chooseAttack() {
    std::vector<State> options = {State::DashWindup, State::Ring, State::Lasers};
    if (m_minions < 6)
        options.push_back(State::Summon);
    if (m_phase2)
        options.push_back(State::Spiral);   // новая способность после падения

    // одну и ту же атаку два раза подряд не повторяем
    if (options.size() > 1)
        options.erase(std::remove(options.begin(), options.end(), m_lastAttack), options.end());

    const int index = QRandomGenerator::global()->bounded(static_cast<int>(options.size()));
    m_lastAttack = options[index];
    enterState(m_lastAttack);
}

bool BossEnemy::clampToArena() {
    if (m_arena.width() <= 2 * m_radius || m_arena.height() <= 2 * m_radius)
        return false;
    const double x = std::clamp(m_pos.x(), m_arena.left() + m_radius, m_arena.right() - m_radius);
    const double y = std::clamp(m_pos.y(), m_arena.top() + m_radius, m_arena.bottom() - m_radius);
    const bool clamped = (x != m_pos.x()) || (y != m_pos.y());
    m_pos = QPointF(x, y);
    return clamped;
}

void BossEnemy::think(double dt) {
    m_stateTime += dt;
    m_time += dt;
    m_rot += (m_phase2 ? 0.9 : 0.45) * dt;
    const double mul = m_phase2 ? 1.35 : 1.0;   // злой босс быстрее

    const double dx = m_target.x() - m_pos.x();
    const double dy = m_target.y() - m_pos.y();
    const double dist = std::hypot(dx, dy);
    const QPointF toTarget = dist > 1.0 ? QPointF(dx / dist, dy / dist) : QPointF(0.0, 1.0);

    switch (m_state) {
    case State::Entering: {
        // плавный спуск сверху, к концу замедляется
        const double t = std::min(1.0, m_stateTime / kEnterTime);
        const double e = 1.0 - std::pow(1.0 - t, 3.0);
        m_pos.setY(m_startY + (kRestY - m_startY) * e);
        if (t >= 1.0) {
            m_shake = 0.7;      // приземлился - экран трясётся
            toIdle(1.3);
        }
        break;
    }

    case State::Idle:
        m_pos += toTarget * (kWalkSpeed * mul) * dt;
        clampToArena();
        m_cooldown -= dt;
        if (m_cooldown <= 0.0)
            chooseAttack();
        break;

    case State::DashWindup:
        if (m_stateTime >= (m_phase2 ? 0.55 : 0.85)) {
            m_dashDir = toTarget;           // направление запоминается в конце подготовки
            enterState(State::Dashing);
        }
        break;

    case State::Dashing: {
        m_pos += m_dashDir * (kDashSpeed * mul) * dt;
        const bool hitWall = clampToArena();
        if (m_stateTime >= 0.6 || hitWall) {
            if (hitWall)
                m_shake = 0.4;
            toIdle(m_phase2 ? 0.7 : 1.1);
        }
        break;
    }

    case State::Ring:
        if (m_ringsLeft > 0) {
            m_ringTimer -= dt;
            if (m_ringTimer <= 0.0) {
                fireRing();
                --m_ringsLeft;
                ++m_ringIndex;
                m_ringTimer = 0.55;
                if (m_ringsLeft == 0)
                    m_recover = 0.6;
            }
        } else {
            m_recover -= dt;
            if (m_recover <= 0.0)
                toIdle(m_phase2 ? 0.8 : 1.4);
        }
        break;

    case State::Lasers: {
        const double total = (m_phase2 ? 0.8 : 1.0) + 0.35 + 0.6;   // предупреждение + вспышка + пауза
        if (m_stateTime >= total)
            toIdle(m_phase2 ? 0.8 : 1.3);
        break;
    }

    case State::Summon:
        if (!m_summoned && m_stateTime >= 0.8) {
            summonNearby();
            m_summoned = true;
        }
        if (m_summoned && m_stateTime >= 1.4)
            toIdle(1.0);
        break;

    case State::Spiral: {
        m_spiralTimer -= dt;
        while (m_spiralTimer <= 0.0) {
            // две ветви спирали в противоположные стороны
            for (int arm = 0; arm < 2; ++arm) {
                const double a = m_spiralAngle + arm * kPi;
                const QPointF dir(std::cos(a), std::sin(a));
                auto bullet = std::make_unique<Projectile>(m_pos + dir * (m_radius * 0.8),
                                                           dir * 250.0, 7, false);
                bullet->setColor(QColor(255, 150, 50));
                bullet->setLifetime(4.0);
                m_pending.bullets.push_back(std::move(bullet));
            }
            m_spiralAngle += 0.38;
            m_spiralTimer += 0.06;
        }
        if (m_stateTime >= 3.5)
            toIdle(1.1);
        break;
    }

    case State::Falling: {
        // лежит, пока не побеждено подкрепление (но минимум 3,5 секунды)
        const bool minimumDone = m_stateTime >= 3.5;
        if ((minimumDone && m_minions == 0) || m_stateTime >= 45.0)
            enterState(State::Rising);
        break;
    }

    case State::Rising:
        if (m_stateTime >= kRiseTime) {
            m_shake = 0.9;
            toIdle(0.8);
        }
        break;
    }
}

void BossEnemy::fireRing() {
    const int n = m_phase2 ? 30 : 22;
    const int damage = m_phase2 ? 10 : 8;
    // каждое следующее кольцо сдвинуто, чтобы щели не совпадали
    const double offset = (m_ringIndex % 2 == 1) ? kPi / n : 0.0;
    for (int i = 0; i < n; ++i) {
        const double a = offset + i * 2.0 * kPi / n;
        const QPointF dir(std::cos(a), std::sin(a));
        auto bullet = std::make_unique<Projectile>(m_pos + dir * (m_radius * 0.9),
                                                   dir * 250.0, damage, false);
        bullet->setSize(6.0);
        bullet->setLifetime(4.0);
        m_pending.bullets.push_back(std::move(bullet));
    }
    m_pending.sounds.push_back(Sound::BossRing);
}

void BossEnemy::spawnLasers() {
    const double base = std::atan2(m_target.y() - m_pos.y(), m_target.x() - m_pos.x());
    const int n = m_phase2 ? 5 : 3;
    const double step = 0.42;                       // угол между лучами
    const double telegraph = m_phase2 ? 0.8 : 1.0;  // время на то, чтобы увернуться
    for (int i = 0; i < n; ++i) {
        const double a = base + (i - (n - 1) / 2.0) * step;
        m_pending.beams.push_back(
            std::make_unique<LaserBeam>(m_pos, a, telegraph, 0.35, m_phase2 ? 35 : 28));
    }
    m_pending.sounds.push_back(Sound::LaserWarn);
}

void BossEnemy::summonNearby() {
    QRandomGenerator* rng = QRandomGenerator::global();
    for (int i = 0; i < 4; ++i) {
        const double a = rng->generateDouble() * 2.0 * kPi;
        QPointF pos = m_pos + QPointF(std::cos(a), std::sin(a)) * (m_radius + 55.0);
        if (m_arena.width() > 60.0 && m_arena.height() > 60.0) {
            pos.setX(std::clamp(pos.x(), m_arena.left() + 25.0, m_arena.right() - 25.0));
            pos.setY(std::clamp(pos.y(), m_arena.top() + 25.0, m_arena.bottom() - 25.0));
        }
        const EnemyKind kind = (m_phase2 && i == 0) ? EnemyKind::Star : EnemyKind::Triangle;
        m_pending.summons.push_back({kind, pos});
    }
}

void BossEnemy::summonWave() {
    const EnemyKind kinds[] = {
        EnemyKind::Triangle, EnemyKind::Triangle, EnemyKind::Triangle,
        EnemyKind::Triangle, EnemyKind::Triangle,
        EnemyKind::Star, EnemyKind::Star,
        EnemyKind::Square, EnemyKind::Square,
    };
    for (EnemyKind kind : kinds)
        m_pending.summons.push_back({kind, randomEdgePoint(m_arena)});
}

void BossEnemy::collectActions(EnemyActions& out) {
    for (auto& b : m_pending.bullets) out.bullets.push_back(std::move(b));
    for (auto& b : m_pending.beams) out.beams.push_back(std::move(b));
    for (const auto& s : m_pending.summons) out.summons.push_back(s);
    for (Sound s : m_pending.sounds) out.sounds.push_back(s);
    m_pending.bullets.clear();
    m_pending.beams.clear();
    m_pending.summons.clear();
    m_pending.sounds.clear();
}

void BossEnemy::draw(QPainter& p) const {
    p.save();
    p.translate(m_pos);

    // падение и подъём: босс сплющивается и распрямляется
    double scaleY = 1.0;
    if (m_state == State::Falling) {
        scaleY = 1.0 - 0.5 * std::min(1.0, m_stateTime / kFallAnim);
    } else if (m_state == State::Rising) {
        const double t = std::min(1.0, m_stateTime / kRiseTime);
        scaleY = 0.5 + 0.5 * (1.0 - std::pow(1.0 - t, 2.0));
    }
    p.scale(1.0, scaleY);

    const bool lying = (m_state == State::Falling);

    // огненная аура злого босса
    if (m_phase2) {
        const double pulse = 0.6 + 0.4 * std::sin(m_time * 5.0);
        QRadialGradient aura(QPointF(0, 0), m_radius * 1.9);
        aura.setColorAt(0.4, QColor(255, 70, 30, static_cast<int>(110 * pulse)));
        aura.setColorAt(1.0, QColor(255, 70, 30, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(aura);
        p.drawEllipse(QPointF(0, 0), m_radius * 1.9, m_radius * 1.9);
    }

    QColor body = m_phase2 ? QColor(165, 28, 36) : QColor(95, 24, 70);
    if (lying)
        body = body.darker(150);
    if (isCharging() && std::sin(m_time * 28.0) > 0.0)
        body = body.lighter(170);       // мигает перед атакой

    // два шестиугольника: внешний и вращающийся в обратную сторону внутренний
    QPolygonF outer, inner;
    for (int i = 0; i < 6; ++i) {
        const double a = m_rot + i * kPi / 3.0;
        outer << QPointF(std::cos(a) * m_radius, std::sin(a) * m_radius);
        const double b = -m_rot * 1.3 + i * kPi / 3.0;
        inner << QPointF(std::cos(b) * m_radius * 0.62, std::sin(b) * m_radius * 0.62);
    }
    p.setPen(QPen(QColor(15, 4, 10), 6, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
    p.setBrush(tint(body));
    p.drawPolygon(outer);
    p.setPen(QPen(QColor(15, 4, 10), 4, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
    p.setBrush(body.darker(160));
    p.drawPolygon(inner);

    // светящееся ядро (когда босс лежит, почти гаснет)
    const double glow = lying ? 0.25 : 0.75 + 0.25 * std::sin(m_time * 6.0);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 70, 50, static_cast<int>(150 * glow)));
    p.drawEllipse(QPointF(0, 0), m_radius * 0.34, m_radius * 0.34);
    p.setBrush(QColor(255, 235, 220, static_cast<int>(255 * glow)));
    p.drawEllipse(QPointF(0, 0), m_radius * 0.16, m_radius * 0.16);

    p.restore();
}
