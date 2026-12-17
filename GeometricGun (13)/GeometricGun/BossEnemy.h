#pragma once
#include "Enemy.h"

// Финальный босс - большой шестиугольник.
// Работает как машина состояний: выход -> (отдых -> атака)... -> на половине
// здоровья падает, приходит подкрепление, встаёт злее и получает новую атаку.
class BossEnemy : public Enemy {
public:
    explicit BossEnemy(const QPointF& startPos);

    void draw(QPainter& p) const override;
    QColor effectColor() const override { return QColor(255, 70, 50); }
    bool isDashing() const { return m_state == State::Dashing; }   // для следа за рывком
    void takeDamage(int amount) override;                // в некоторые моменты босс неуязвим
    void collectActions(EnemyActions& out) override;     // кольцо пуль, лучи, помощники
    double dropChance() const override { return 0.0; }

    void setMinionCount(int count) { m_minions = count; }   // сколько других врагов на поле
    bool isEnraged() const { return m_phase2; }
    double consumeShake() {                                  // дрожание экрана (приземление, падение)
        const double s = m_shake;
        m_shake = 0.0;
        return s;
    }

protected:
    void think(double dt) override;

private:
    enum class State {
        Entering,    // спускается сверху
        Idle,        // идёт к игроку, ждёт следующую атаку
        DashWindup,  // готовится к рывку
        Dashing,     // рывок на игрока
        Ring,        // кольцо пуль
        Lasers,      // лазерные лучи
        Summon,      // призыв помощников
        Spiral,      // спираль пуль (только после падения)
        Falling,     // упал на половине здоровья, неуязвим, идёт подкрепление
        Rising       // встаёт, становится злее
    };

    void enterState(State s);
    void toIdle(double cooldown);
    void chooseAttack();
    void fireRing();
    void spawnLasers();
    void summonNearby();
    void summonWave();
    bool clampToArena();      // true, если упёрся в край
    bool isCharging() const;  // готовится к атаке (мигает)

    State m_state = State::Entering;
    State m_lastAttack = State::Idle;
    double m_stateTime = 0.0;
    double m_time = 0.0;
    double m_cooldown = 0.0;
    double m_rot = 0.0;
    double m_startY;
    double m_shake = 0.0;
    bool m_phase2 = false;          // босс "разозлился"
    bool m_phase2Started = false;   // падение уже было
    int m_minions = 0;

    // данные атак
    QPointF m_dashDir{0, 0};
    int m_ringsLeft = 0;
    int m_ringIndex = 0;
    double m_ringTimer = 0.0;
    double m_recover = 0.0;
    bool m_summoned = false;
    double m_spiralTimer = 0.0;
    double m_spiralAngle = 0.0;

    EnemyActions m_pending;   // что босс создал в этом кадре
};
