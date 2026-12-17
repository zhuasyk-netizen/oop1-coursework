#include "GameWidget.h"
#include <QApplication>
#include <QFocusEvent>
#include <QFontMetricsF>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QResizeEvent>
#include <algorithm>
#include <cmath>
#include "SquareEnemy.h"
#include "StarEnemy.h"
#include "TriangleEnemy.h"
#include "Weapons.h"

namespace {
constexpr double kPi = 3.14159265358979323846;

// убирает из списка все "мёртвые" объекты
template <class T>
void removeDead(std::vector<std::unique_ptr<T>>& v) {
    v.erase(std::remove_if(v.begin(), v.end(),
                           [](const std::unique_ptr<T>& o) { return !o->isAlive(); }),
            v.end());
}

// Фабрика: по виду врага создаёт нужный объект (паттерн Factory)
std::unique_ptr<Enemy> createEnemy(EnemyKind kind, const QPointF& pos) {
    switch (kind) {
    case EnemyKind::Square:
        return std::make_unique<SquareEnemy>(pos);
    case EnemyKind::Star:
        return std::make_unique<StarEnemy>(pos);
    case EnemyKind::Triangle:
    default:
        return std::make_unique<TriangleEnemy>(pos);
    }
}

// Фабрика оружия по номеру (1 - пистолет ... 4 - плазменная пушка)
std::unique_ptr<Weapon> makeWeapon(int index) {
    switch (index) {
    case 2:  return std::make_unique<Shotgun>();
    case 3:  return std::make_unique<LaserRifle>();
    case 4:  return std::make_unique<PlasmaCannon>();
    default: return std::make_unique<Pistol>();
    }
}

QString noticeFor(int weaponIndex) {
    return QString("Новое оружие: %1").arg(makeWeapon(weaponIndex)->name());
}

QPolygonF regularPolygon(const QPointF& c, double r, int n, double rot) {
    QPolygonF poly;
    for (int i = 0; i < n; ++i) {
        const double a = rot + i * 2.0 * kPi / n;
        poly << QPointF(c.x() + std::cos(a) * r, c.y() + std::sin(a) * r);
    }
    return poly;
}

QPolygonF starPolygon(const QPointF& c, double outer, double rot) {
    QPolygonF poly;
    for (int i = 0; i < 10; ++i) {
        const double a = rot - kPi / 2.0 + i * kPi / 5.0;
        const double r = (i % 2 == 0) ? outer : outer * 0.45;
        poly << QPointF(c.x() + std::cos(a) * r, c.y() + std::sin(a) * r);
    }
    return poly;
}

constexpr int kDefaultKeys[5] = {'W', 'S', 'A', 'D', 'R'};
}

GameWidget::GameWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(800, 600);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);   // окно закрашивается целиком само: Qt не тратит время на фон

    m_settings.load();
    applyAudioVolumes();

    // плавающие фигуры для фона меню
    QRandomGenerator* rng = QRandomGenerator::global();
    for (int i = 0; i < 14; ++i) {
        Decor d;
        d.kind = i % 5;
        d.pos = QPointF(rng->bounded(1000), rng->bounded(700));
        d.vel = QPointF(rng->bounded(-30, 31), rng->bounded(-30, 31));
        d.size = 18.0 + rng->bounded(24);
        d.rot = rng->generateDouble() * 6.28;
        d.rotSpeed = (rng->generateDouble() - 0.5) * 0.8;
        m_decor.push_back(d);
    }

    buildMenus();
    restartGame();
    warmUp();

    // Точный таймер: обычный таймер Windows "округляет" 16 мс до 15-31 мс,
    // из-за чего кадры шли неровно и FPS "скакал".
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &GameWidget::tick);
    applyFpsLimit();
    m_timer.start();
    m_clock.start();
}

// ============================ настройки ============================

void GameWidget::applyFpsLimit() {
    m_timer.setInterval(1000 / std::max(1, m_settings.fpsLimit));
}

void GameWidget::applyAudioVolumes() {
    m_audio.setVolumes(m_settings.masterVolume, m_settings.musicVolume, m_settings.sfxVolume);
}

void GameWidget::previewSfx() {
    if (m_menuTime - m_lastPreview > 0.15) {      // не чаще нескольких раз в секунду
        m_lastPreview = m_menuTime;
        m_audio.play(Sound::PistolShot, 0.8);
    }
}

void GameWidget::updateMusic() {
    const bool inGame = (m_screen == Screen::Playing || m_screen == Screen::Paused ||
                         (m_screen == Screen::Settings && m_settingsReturn == Screen::Paused));
    Music wanted = Music::Menu;
    if (inGame)
        wanted = isFinished() ? Music::None : (m_waves.isBossWave() ? Music::Boss : Music::Game);
    m_audio.playMusic(wanted);
    // на паузе музыка тише
    m_audio.setMusicDucked(m_screen == Screen::Paused ||
                           (m_screen == Screen::Settings && m_settingsReturn == Screen::Paused));
}

QString GameWidget::keyName(int key) const {
    switch (key) {
    case Qt::Key_Up:    return QString("↑");
    case Qt::Key_Down:  return QString("↓");
    case Qt::Key_Left:  return QString("←");
    case Qt::Key_Right: return QString("→");
    case Qt::Key_Space: return QString("Пробел");
    default: break;
    }
    const QString name = QKeySequence(key).toString(QKeySequence::NativeText);
    return name.isEmpty() ? QString("?") : name;
}

// Какую клавишу запоминаем при переназначении. На русской раскладке буква даёт русский
// код клавиши, поэтому берём код физической клавиши (латинская буква), как для WASD в игре.
int GameWidget::bindableKey(const QKeyEvent* e) const {
    int key = e->key();
    if (key > 0xFF) {
        const int vk = static_cast<int>(e->nativeVirtualKey());
        if (vk >= 'A' && vk <= 'Z')
            key = vk;
    }
    return key;
}

// ============================ меню и экраны ============================

void GameWidget::buildMenus() {
    auto onOff = [](bool v) { return v ? QString("ВКЛ") : QString("ВЫКЛ"); };

    // --- главное меню ---
    m_mainMenu.clear();
    m_mainMenu.addTextField("ИМЯ ГЕРОЯ", &m_settings.playerName);
    m_mainMenu.addButton("Играть", [this] { startGame(GameMode::Campaign); }, nullptr,
                         "Три волны врагов и финальный босс");
    m_mainMenu.addButton("Бесконечный режим", [this] { startGame(GameMode::Endless); }, nullptr,
                         "Враги не кончаются, и с каждой волной их всё больше");
    m_mainMenu.addButton("Настройки", [this] { openSettings(Screen::MainMenu); }, nullptr,
                         "Видео, звук и управление");
    m_mainMenu.addButton("Об игре", [this] { openAbout(); }, nullptr,
                         "О проекте: тема, цель и задачи");
    m_mainMenu.addButton("Выход", [this] { close(); });
    m_mainMenu.setSelected(1);   // сразу выбрана кнопка "Играть"

    // --- пауза ---
    m_pauseMenu.clear();
    m_pauseMenu.addButton("Продолжить", [this] { resumeGame(); });
    m_pauseMenu.addButton("Настройки", [this] { openSettings(Screen::Paused); });
    m_pauseMenu.addButton("Начать заново", [this] { startGame(m_mode); });
    m_pauseMenu.addButton("В главное меню", [this] { goToMainMenu(); });

    // --- настройки: главная страница ---
    m_settingsMenu.clear();
    m_settingsMenu.addButton("Видео", [this] { openSettingsPage(SettingsPage::Video); }, nullptr,
                             "Эффекты, дрожание экрана, полный экран, частота кадров");
    m_settingsMenu.addButton("Звук", [this] { openSettingsPage(SettingsPage::Audio); }, nullptr,
                             "Громкость музыки и звуковых эффектов");
    m_settingsMenu.addButton("Управление", [this] { openSettingsPage(SettingsPage::Controls); }, nullptr,
                             "Назначение клавиш");
    m_settingsMenu.addButton("Назад", [this] { handleEscape(); });

    // --- настройки: видео ---
    m_videoMenu.clear();
    m_videoMenu.setItemWidth(520);
    m_videoMenu.addButton("Дрожание экрана",
        [this] { m_settings.screenShake = !m_settings.screenShake; m_settings.save(); },
        [this, onOff] { return onOff(m_settings.screenShake); },
        "Трясти экран при ударах и появлении босса");
    m_videoMenu.addButton("Эффекты",
        [this] { m_settings.effects = !m_settings.effects; m_settings.save(); },
        [this, onOff] { return onOff(m_settings.effects); },
        "Искры, осколки, вспышки. Если игра тормозит, выключите");
    m_videoMenu.addButton("Показывать FPS",
        [this] { m_settings.showFps = !m_settings.showFps; m_settings.save(); },
        [this, onOff] { return onOff(m_settings.showFps); },
        "Счётчик кадров в секунду в углу экрана");
    m_videoMenu.addButton("Лимит кадров",
        [this] {
            m_settings.fpsLimit = (m_settings.fpsLimit == 30) ? 60 : (m_settings.fpsLimit == 60 ? 120 : 30);
            applyFpsLimit();
            m_settings.save();
        },
        [this] { return QString::number(m_settings.fpsLimit); },
        "Больше - плавнее, но выше нагрузка на компьютер");
    m_videoMenu.addButton("Полный экран",
        [this] {
            m_settings.fullscreen = !m_settings.fullscreen;
            m_settings.save();
            if (m_settings.fullscreen) showFullScreen(); else showNormal();
        },
        [this, onOff] { return onOff(m_settings.fullscreen); },
        "Играть на весь экран");
    m_videoMenu.addButton("Назад", [this] { handleEscape(); });

    // --- настройки: звук ---
    m_audioMenu.clear();
    m_audioMenu.setItemWidth(520);
    m_audioMenu.addSlider("Общая громкость", &m_settings.masterVolume,
        [this] { applyAudioVolumes(); m_settings.save(); },
        "Влево/вправо или мышью. Меняет громкость всей игры");
    m_audioMenu.addSlider("Музыка", &m_settings.musicVolume,
        [this] { applyAudioVolumes(); m_settings.save(); },
        "Громкость фоновой музыки");
    m_audioMenu.addSlider("Звуковые эффекты", &m_settings.sfxVolume,
        [this] { applyAudioVolumes(); m_settings.save(); previewSfx(); },
        "Выстрелы, взрывы, урон и другие звуки");
    m_audioMenu.addButton("Назад", [this] { handleEscape(); });

    // --- настройки: управление ---
    static const char* const actionNames[5] = {"Вверх", "Вниз", "Влево", "Вправо", "Перезарядка"};
    m_controlsMenu.clear();
    m_controlsMenu.setItemWidth(520);
    for (int i = 0; i < 5; ++i) {
        m_controlsMenu.addButton(actionNames[i],
            [this, i] { m_bindingAction = i; },
            [this, i] {
                return m_bindingAction == i ? QString("нажмите клавишу...") : keyName(m_settings.keys[i]);
            },
            "Нажмите на пункт, затем на новую клавишу. Esc - отмена");
    }
    m_controlsMenu.addButton("Сбросить по умолчанию",
        [this] {
            for (int i = 0; i < 5; ++i)
                m_settings.keys[i] = kDefaultKeys[i];
            m_settings.save();
        });
    m_controlsMenu.addButton("Назад", [this] { handleEscape(); });

    // --- об игре ---
    m_aboutMenu.clear();
    m_aboutMenu.setItemWidth(0);   // ширина кнопки задаётся при рисовании
    m_aboutMenu.addButton("Назад", [this] { handleEscape(); });

    // --- конец игры ---
    m_endMenu.clear();
    m_endMenu.addButton("Играть снова", [this] { startGame(m_mode); });
    m_endMenu.addButton("В главное меню", [this] { goToMainMenu(); });
}

Menu* GameWidget::settingsMenu() {
    switch (m_settingsPage) {
    case SettingsPage::Video:    return &m_videoMenu;
    case SettingsPage::Audio:    return &m_audioMenu;
    case SettingsPage::Controls: return &m_controlsMenu;
    case SettingsPage::Root:     break;
    }
    return &m_settingsMenu;
}

Menu* GameWidget::activeMenu() {
    switch (m_screen) {
    case Screen::MainMenu: return &m_mainMenu;
    case Screen::Settings: return settingsMenu();
    case Screen::About:    return &m_aboutMenu;
    case Screen::Paused:   return &m_pauseMenu;
    case Screen::Playing:  return isFinished() ? &m_endMenu : nullptr;
    }
    return nullptr;
}

QString GameWidget::heroName() const {
    const QString name = m_settings.playerName.trimmed();
    return name.isEmpty() ? QString("Игрок") : name;
}

QString GameWidget::recordText(int index) const {
    if (m_settings.bestScore[index] <= 0)
        return QString("—");
    return QString("%1 (%2)").arg(m_settings.bestScore[index]).arg(m_settings.bestName[index]);
}

void GameWidget::startGame(GameMode mode) {
    m_mode = mode;
    m_settings.save();                                  // имя героя запоминается
    m_waves.setEndless(mode == GameMode::Endless);
    restartGame();
    m_screen = Screen::Playing;
    m_keys.clear();
    m_shooting = false;
    m_clock.restart();
}

void GameWidget::goToMainMenu() {
    m_settings.save();
    m_screen = Screen::MainMenu;
    m_keys.clear();
    m_shooting = false;
    m_mainMenu.setSelected(1);
}

void GameWidget::pauseGame() {
    m_screen = Screen::Paused;
    m_keys.clear();
    m_shooting = false;
    m_pauseMenu.setSelected(0);
}

void GameWidget::resumeGame() {
    m_screen = Screen::Playing;
    m_keys.clear();
    m_clock.restart();
}

void GameWidget::openSettings(Screen from) {
    m_settingsReturn = from;
    m_screen = Screen::Settings;
    m_settingsPage = SettingsPage::Root;
    m_settingsMenu.setSelected(0);
    m_bindingAction = -1;
}

void GameWidget::openAbout() {
    m_screen = Screen::About;
    m_aboutMenu.setSelected(0);
}

void GameWidget::openSettingsPage(SettingsPage page) {
    m_settingsPage = page;
    settingsMenu()->setSelected(0);
    m_bindingAction = -1;
}

void GameWidget::handleEscape() {
    if (m_bindingAction >= 0) {            // отмена выбора новой клавиши
        m_bindingAction = -1;
        return;
    }
    switch (m_screen) {
    case Screen::MainMenu:
        break;
    case Screen::About:
        m_screen = Screen::MainMenu;
        break;
    case Screen::Settings:
        if (m_settingsPage != SettingsPage::Root)
            m_settingsPage = SettingsPage::Root;     // со страницы настроек - на главную страницу настроек
        else
            m_screen = m_settingsReturn;             // оттуда - туда, откуда пришли
        break;
    case Screen::Paused:
        resumeGame();
        break;
    case Screen::Playing:
        if (isFinished())
            goToMainMenu();
        else
            pauseGame();
        break;
    }
}

void GameWidget::finishRun() {
    if (m_runFinished)
        return;
    m_runFinished = true;

    m_audio.play(m_gameOver ? Sound::GameOver : Sound::Victory);

    const int index = (m_mode == GameMode::Endless) ? 1 : 0;
    if (m_score > m_settings.bestScore[index]) {
        m_settings.bestScore[index] = m_score;
        m_settings.bestName[index] = heroName();
        m_settings.save();
        m_newRecord = true;
    }
    m_endMenu.setSelected(0);
}

void GameWidget::updateDecor(double dt) {
    const double w = std::max(width(), 1);
    const double h = std::max(height(), 1);
    for (Decor& d : m_decor) {
        d.pos += d.vel * dt;
        d.rot += d.rotSpeed * dt;
        if (d.pos.x() < -70) d.pos.setX(w + 70);
        if (d.pos.x() > w + 70) d.pos.setX(-70);
        if (d.pos.y() < -70) d.pos.setY(h + 70);
        if (d.pos.y() > h + 70) d.pos.setY(-70);
    }
}

// ============================ игра ============================

bool GameWidget::isFinished() const {
    return m_gameOver || m_waves.state() == WaveManager::State::Finished;
}

void GameWidget::restartGame() {
    m_boss = nullptr;            // босс лежит в m_enemies, который сейчас очистится
    m_player = std::make_unique<Player>(QPointF(width() / 2.0, height() / 2.0));
    m_bullets.clear();
    m_enemies.clear();
    m_pickups.clear();
    m_beams.clear();
    m_effects.clear();
    m_particles.clear();
    m_waves.reset();
    m_score = 0;
    m_gameOver = false;
    m_runFinished = false;
    m_newRecord = false;
    m_weaponWave = 1;
    m_unlockedWeapons = 1;
    m_currentWeapon = 1;
    m_weaponNotice.clear();
    m_bossFade = 0.0;
    m_bossDying = false;
    m_victoryDelay = 0.0;
    m_shake = 0.0;
    m_hurtFlash = 0.0;
    m_whiteFlash = 0.0;
    m_prevWaveState = WaveManager::State::Finished;   // чтобы на первом кадре прозвучал сигнал начала волны
    m_wasReloading = false;
}

void GameWidget::equipWeapon(int index) {
    m_currentWeapon = index;
    m_player->setWeapon(makeWeapon(index));
}

void GameWidget::giveWeaponForWave(int wave) {
    // с каждой новой волной открывается новое оружие (всего 4)
    const int index = std::min(wave, 4);
    if (index > m_unlockedWeapons) {
        m_unlockedWeapons = index;
        equipWeapon(index);
        m_weaponNotice = noticeFor(index);
    } else {
        m_weaponNotice.clear();
    }
}

void GameWidget::fxBurst(const QPointF& pos, const QColor& color, int count, double speed,
                         double size, double life) {
    if (m_settings.effects)
        m_particles.burst(pos, color, count, speed, size, life);
}

void GameWidget::addShake(double seconds) {
    if (m_settings.screenShake)
        m_shake = std::max(m_shake, seconds);
}

void GameWidget::spawnEnemyAt(EnemyKind kind, const QPointF& pos) {
    m_enemies.push_back(createEnemy(kind, pos));
}

void GameWidget::spawnEnemy(EnemyKind kind) {
    QRandomGenerator* rng = QRandomGenerator::global();
    const int w = std::max(width(), 1);
    const int h = std::max(height(), 1);
    const double margin = 40.0;

    // появляется за краем экрана, с случайной стороны
    QPointF pos;
    switch (rng->bounded(4)) {
    case 0:  pos = QPointF(rng->bounded(w), -margin); break;
    case 1:  pos = QPointF(rng->bounded(w), h + margin); break;
    case 2:  pos = QPointF(-margin, rng->bounded(h)); break;
    default: pos = QPointF(w + margin, rng->bounded(h)); break;
    }
    spawnEnemyAt(kind, pos);
}

void GameWidget::spawnBoss() {
    // босс появляется над экраном и сам спускается вниз
    auto boss = std::make_unique<BossEnemy>(QPointF(width() / 2.0, -170.0));
    m_boss = boss.get();
    m_enemies.push_back(std::move(boss));
}

void GameWidget::onEnemyKilled(const Enemy& enemy) {
    m_score += enemy.scoreValue();

    // осколки цвета врага (у босса - целый фейерверк) и звук
    const bool big = enemy.radius() > 50.0;
    fxBurst(enemy.pos(), enemy.effectColor(), big ? 90 : 16, big ? 420 : 230, big ? 4.5 : 3.5, big ? 1.0 : 0.7);
    m_audio.play(Sound::EnemyDie, big ? 1.4 : 1.0);

    // случайно выпадает аптечка (шанс зависит от врага)
    if (QRandomGenerator::global()->generateDouble() < enemy.dropChance())
        m_pickups.push_back(std::make_unique<HealthPickup>(enemy.pos()));
}

void GameWidget::explode(Projectile& shell) {
    if (!shell.takeExplosion())
        return;                      // не взрывной снаряд или уже взорвался

    const QPointF center = shell.pos();
    const double radius = shell.explosionRadius();
    m_effects.push_back(std::make_unique<Explosion>(center, radius, QColor(190, 110, 255)));
    fxBurst(center, QColor(210, 150, 255), 45, 340, 3.5, 0.7);
    if (m_settings.effects)
        m_particles.ring(center, QColor(240, 215, 255, 220), 28, 300, 2.6, 0.45);   // ударная волна
    addShake(0.18);
    m_audio.play(Sound::Explosion, 0.9);

    for (auto& enemy : m_enemies) {
        if (!enemy->isAlive()) continue;
        const QPointF d = enemy->pos() - center;
        const double dist = std::hypot(d.x(), d.y());
        const double reach = radius + enemy->radius();
        if (dist > reach) continue;
        if (enemy->blocksShot(center)) continue;     // щит гасит взрыв, как и пулю

        // в центре взрыва урон полный, к краю падает до 60%
        const double factor = 1.0 - 0.4 * std::min(1.0, dist / reach);
        enemy->takeDamage(static_cast<int>(std::lround(shell.damage() * factor)));
        if (!enemy->isAlive())
            onEnemyKilled(*enemy);
    }
}

void GameWidget::separateEnemies() {
    for (size_t i = 0; i < m_enemies.size(); ++i) {
        for (size_t j = i + 1; j < m_enemies.size(); ++j) {
            Enemy& a = *m_enemies[i];
            Enemy& b = *m_enemies[j];
            const QPointF d = a.pos() - b.pos();
            const double dist = std::hypot(d.x(), d.y());
            const double minDist = a.radius() + b.radius();
            if (dist >= minDist) continue;
            if (dist < 0.001) {
                a.move(QPointF(0.5, 0.0));
                continue;
            }
            const QPointF push = d / dist * (minDist - dist);   // на сколько нужно разойтись
            if (&a == m_boss)        b.move(-push);             // босса никто не двигает
            else if (&b == m_boss)   a.move(push);
            else { a.move(push * 0.5); b.move(-push * 0.5); }
        }
    }
}

void GameWidget::handleCollisions() {
    // пули игрока попадают во врагов
    for (auto& bullet : m_bullets) {
        if (!bullet->isAlive() || !bullet->fromPlayer()) continue;
        for (auto& enemy : m_enemies) {
            if (!enemy->isAlive() || !bullet->collidesWith(*enemy)) continue;
            if (bullet->isPiercing() && bullet->alreadyHit(enemy.get())) continue;

            if (bullet->isExplosive()) {        // плазма взрывается при контакте
                bullet->kill();
                explode(*bullet);
                break;
            }

            // полиморфизм: у квадрата щит поглощает пулю (даже пробивающую)
            if (enemy->blocksShot(bullet->pos())) {
                fxBurst(bullet->pos(), QColor(150, 220, 255), 6, 210, 2.4, 0.35);
                m_audio.play(Sound::ShieldBlock);
                bullet->kill();
                break;
            }

            enemy->takeDamage(bullet->damage());
            if (enemy->isAlive()) {
                fxBurst(bullet->pos(), QColor(255, 235, 140), 4, 160, 2.2, 0.35);   // искры от попадания
                m_audio.play(Sound::EnemyHit);
            } else {
                onEnemyKilled(*enemy);
            }

            if (bullet->isPiercing()) {
                bullet->markHit(enemy.get());   // летит дальше, эту цель второй раз не бьёт
            } else {
                bullet->kill();
                break;
            }
        }
    }
    // пули врагов попадают в игрока
    for (auto& bullet : m_bullets) {
        if (!bullet->isAlive() || bullet->fromPlayer()) continue;
        if (bullet->collidesWith(*m_player)) {
            m_player->takeDamage(bullet->damage());
            bullet->kill();
        }
    }
    // лазеры босса
    for (auto& beam : m_beams) {
        if (beam->isAlive() && !beam->alreadyHit() && beam->hits(*m_player)) {
            m_player->takeDamage(beam->damage());
            beam->markHit();
        }
    }
    // игрок подбирает аптечки (если здоровье не полное)
    for (auto& pickup : m_pickups) {
        if (pickup->isAlive() && m_player->hp() < m_player->maxHp() &&
            pickup->collidesWith(*m_player)) {
            m_player->heal(pickup->healAmount());
            fxBurst(pickup->pos(), QColor(90, 230, 130), 14, 180, 3.0, 0.5);
            m_audio.play(Sound::Pickup);
            pickup->kill();
        }
    }
    // враги бьют игрока при касании
    for (auto& enemy : m_enemies) {
        if (enemy->isAlive() && enemy->collidesWith(*m_player)) {
            const int damage = enemy->tryAttack();
            if (damage > 0)
                m_player->takeDamage(damage);
        }
    }
}

void GameWidget::tick() {
    double dt = m_clock.restart() / 1000.0;
    if (dt > 0.05) dt = 0.05;   // защита от больших скачков времени

    m_menuTime += dt;
    ++m_fpsFrames;
    m_fpsTimer += dt;
    if (m_fpsTimer >= 0.5) {
        m_fps = static_cast<int>(m_fpsFrames / m_fpsTimer + 0.5);
        m_fpsFrames = 0;
        m_fpsTimer = 0.0;
    }

    updateMusic();

    if (m_screen != Screen::Playing) {      // меню и пауза: игра стоит
        if (m_screen != Screen::Paused)
            updateDecor(dt);
        update();
        return;
    }

    m_hurtFlash = std::max(0.0, m_hurtFlash - dt);
    m_whiteFlash = std::max(0.0, m_whiteFlash - dt);
    m_shake = std::max(0.0, m_shake - dt);

    if (isFinished()) {                     // конец игры: эффекты ещё догорают
        m_particles.update(dt);
        for (auto& effect : m_effects)
            effect->update(dt);
        removeDead(m_effects);
        update();
        return;
    }

    m_pulse += dt;

    // фон: к бою с боссом плавно становится тёмным и злобным
    const double fadeTarget = m_waves.isBossWave() ? 1.0 : 0.0;
    if (m_bossFade < fadeTarget)
        m_bossFade = std::min(fadeTarget, m_bossFade + dt / 2.5);
    else if (m_bossFade > fadeTarget)
        m_bossFade = std::max(fadeTarget, m_bossFade - dt / 0.5);

    // --- ввод (клавиши берутся из настроек, стрелки работают всегда) ---
    QPointF dir(0, 0);
    if (keyDown(m_settings.keys[0]) || keyDown(Qt::Key_Up))    dir.ry() -= 1;
    if (keyDown(m_settings.keys[1]) || keyDown(Qt::Key_Down))  dir.ry() += 1;
    if (keyDown(m_settings.keys[2]) || keyDown(Qt::Key_Left))  dir.rx() -= 1;
    if (keyDown(m_settings.keys[3]) || keyDown(Qt::Key_Right)) dir.rx() += 1;

    m_player->setMoveDirection(dir);
    m_player->setAimTarget(m_mousePos);
    m_player->setBounds(QRectF(rect()));
    m_player->update(dt);

    if (m_shooting) {
        auto shots = m_player->tryShoot();
        if (!shots.empty()) {
            static const Sound shotSounds[4] = {Sound::PistolShot, Sound::ShotgunShot,
                                                Sound::LaserShot, Sound::PlasmaShot};
            m_audio.play(shotSounds[std::clamp(m_currentWeapon, 1, 4) - 1]);
            if (m_settings.effects)         // вспышка у дула
                m_particles.spray(shots.front()->pos(), m_player->aimAngle(), 0.35,
                                  QColor(255, 225, 150), 5, 260, 2.6, 0.22);
            for (auto& bullet : shots)
                m_bullets.push_back(std::move(bullet));
        }
    }

    // звук перезарядки: играет, когда она только началась
    const bool reloading = m_player->weapon().isReloading();
    if (reloading && !m_wasReloading)
        m_audio.play(Sound::Reload);
    m_wasReloading = reloading;

    // --- волны: менеджер говорит, кого пора создать ---
    const auto before = m_waves.state();
    for (EnemyKind kind : m_waves.update(dt, static_cast<int>(m_enemies.size())))
        spawnEnemy(kind);
    if (before == WaveManager::State::Banner &&
        m_waves.state() == WaveManager::State::BossFight)
        spawnBoss();
    if (m_waves.state() == WaveManager::State::Banner &&
        m_prevWaveState != WaveManager::State::Banner)
        m_audio.play(Sound::WaveStart);                  // сигнал начала волны
    m_prevWaveState = m_waves.state();

    // новая волна - новое оружие
    if (m_waves.wave() != m_weaponWave) {
        m_weaponWave = m_waves.wave();
        giveWeaponForWave(m_weaponWave);
    }

    // --- обновление врагов ---
    const QRectF arena(rect());
    if (m_boss)
        m_boss->setMinionCount(static_cast<int>(m_enemies.size()) - 1);   // все, кроме босса

    std::vector<SummonRequest> summons;
    for (auto& enemy : m_enemies) {
        enemy->setTarget(m_player->pos());
        enemy->setArena(arena);
        enemy->update(dt);

        // полиморфизм: у стрелков вернётся пуля, у остальных - nullptr
        if (auto bullet = enemy->tryShoot()) {
            m_audio.play(Sound::EnemyShoot);
            m_bullets.push_back(std::move(bullet));
        }

        // у босса: кольцо пуль, лучи, призыв помощников, звуки
        EnemyActions actions;
        enemy->collectActions(actions);
        for (auto& b : actions.bullets) m_bullets.push_back(std::move(b));
        for (auto& beam : actions.beams) m_beams.push_back(std::move(beam));
        for (const auto& s : actions.summons) summons.push_back(s);
        for (Sound s : actions.sounds) m_audio.play(s);
    }
    for (const auto& s : summons)              // добавляем уже после цикла
        spawnEnemyAt(s.kind, s.pos);

    if (m_boss) {
        const double shake = m_boss->consumeShake();
        if (shake > 0.0) {
            addShake(shake);
            m_audio.play(shake > 0.8 ? Sound::BossRoar : Sound::BossLand);
            if (shake > 0.3 && m_settings.effects)   // пыль от приземления и падения
                m_particles.ring(m_boss->pos() + QPointF(0, 50), QColor(205, 175, 150, 210),
                                 36, 280, 4.0, 0.8);
        }
        if (m_boss->isDashing() && m_settings.effects)       // след за рывком
            m_particles.trail(m_boss->pos(), QColor(255, 70, 60, 150), 26.0, 0.35);
    }
    separateEnemies();

    for (auto& pickup : m_pickups)
        pickup->update(dt);
    bool laserFired = false;
    for (auto& beam : m_beams) {
        beam->update(dt);
        if (beam->consumeActivation())
            laserFired = true;
    }
    if (laserFired)
        m_audio.play(Sound::LaserFire);              // один звук на все лучи сразу
    for (auto& effect : m_effects)
        effect->update(dt);
    m_particles.update(dt);

    const QRectF field = QRectF(rect()).adjusted(-50, -50, 50, 50);
    for (auto& bullet : m_bullets) {
        bullet->update(dt);
        if (!field.contains(bullet->pos()))
            bullet->kill();
        else if (!bullet->isAlive() && bullet->expired())
            explode(*bullet);    // плазма взрывается и в конце полёта (у обычных пуль ничего не делает)
    }

    const int hpBefore = m_player->hp();
    handleCollisions();
    if (m_player->hp() < hpBefore) {           // герой получил урон
        m_audio.play(Sound::PlayerHurt);
        if (m_settings.effects) {
            m_hurtFlash = 0.4;
            m_particles.burst(m_player->pos(), QColor(255, 80, 80), 12, 210, 3.0, 0.5);
        }
        addShake(0.2);
    }

    // --- босс побеждён ---
    if (m_boss && !m_boss->isAlive()) {
        m_effects.push_back(std::make_unique<Explosion>(m_boss->pos(), 280, QColor(255, 120, 60), 0.9));
        m_effects.push_back(std::make_unique<Explosion>(m_boss->pos(), 170, QColor(255, 230, 150), 0.7));
        fxBurst(m_boss->pos(), QColor(255, 120, 60), 140, 440, 4.5, 1.2);
        fxBurst(m_boss->pos(), QColor(255, 230, 150), 80, 280, 3.5, 1.0);
        m_audio.play(Sound::Explosion);
        m_audio.play(Sound::BossRoar);
        if (m_settings.effects)
            m_whiteFlash = 0.6;
        addShake(1.0);
        for (auto& enemy : m_enemies) {
            if (enemy.get() != m_boss)
                enemy->kill();                       // помощники исчезают вместе с боссом
        }
        for (auto& bullet : m_bullets) {
            if (!bullet->fromPlayer())
                bullet->kill();
        }
        for (auto& beam : m_beams)
            beam->kill();
        m_boss = nullptr;
        m_bossDying = true;
        m_victoryDelay = 2.5;
    }
    if (m_bossDying) {
        m_victoryDelay -= dt;
        if (m_victoryDelay <= 0.0) {
            m_bossDying = false;
            m_waves.bossDefeated();                  // показывается экран победы
            finishRun();
        }
    }

    removeDead(m_bullets);
    removeDead(m_enemies);
    removeDead(m_pickups);
    removeDead(m_beams);
    removeDead(m_effects);

    if (!m_player->isAlive()) {
        m_gameOver = true;
        finishRun();
    }

    update();   // перерисовать окно
}

// Лес рисуем ОДИН раз в картинку (при изменении размера окна),
// а не в каждом кадре - так игра не тормозит.
void GameWidget::rebuildBackground() {
    const qreal dpr = devicePixelRatioF();
    m_background = QPixmap((size() * dpr).expandedTo(QSize(1, 1)));
    m_background.setDevicePixelRatio(dpr);

    QPainter p(&m_background);
    p.setRenderHint(QPainter::Antialiasing);

    // фиксированное зерно: лес каждый раз выглядит одинаково
    QRandomGenerator rng(2024);
    auto rnd = [&rng](int lo, int hi) { return rng.bounded(lo, hi); };   // [lo, hi)

    const int w = std::max(width(), 1);
    const int h = std::max(height(), 1);

    // 1. земля с травой
    QLinearGradient grass(0, 0, 0, h);
    grass.setColorAt(0.0, QColor(46, 92, 52));
    grass.setColorAt(1.0, QColor(36, 76, 44));
    p.fillRect(QRect(0, 0, w, h), grass);

    // 2. пятна травы разного оттенка
    p.setPen(Qt::NoPen);
    for (int i = 0; i < 40; ++i) {
        const QPointF c(rnd(0, w), rnd(0, h));
        p.setBrush(QColor(60 + rnd(0, 20), 110 + rnd(0, 25), 62 + rnd(0, 15), 45));
        p.drawEllipse(c, 40.0 + rnd(0, 90), 30.0 + rnd(0, 60));
    }

    // 3. травинки
    for (int i = 0; i < 700; ++i) {
        const double x = rnd(0, w);
        const double y = rnd(0, h);
        p.setPen(QPen(QColor(50, rnd(100, 150), 60, 140), 1.5));
        p.drawLine(QPointF(x, y), QPointF(x + rnd(-3, 4), y - rnd(4, 10)));
    }

    // 4. деревья (вид сверху) - только по краям, чтобы центр поля был чистым
    auto drawTree = [&p](const QPointF& c, double r) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 60));                       // тень
        p.drawEllipse(c + QPointF(8, 10), r * 1.05, r * 0.95);
        p.setBrush(QColor(22, 58, 32));                        // крона
        p.drawEllipse(c, r, r);
        p.setBrush(QColor(30, 76, 40));
        p.drawEllipse(c + QPointF(-r * 0.15, -r * 0.15), r * 0.75, r * 0.75);
        p.setBrush(QColor(42, 98, 52));                        // блик
        p.drawEllipse(c + QPointF(-r * 0.3, -r * 0.3), r * 0.38, r * 0.38);
    };

    int placed = 0;
    for (int tries = 0; tries < 400 && placed < 16; ++tries) {
        const int x = rnd(0, w);
        const int y = rnd(0, h);
        const bool nearEdge = x < 120 || x > w - 120 || y < 100 || y > h - 100;
        if (!nearEdge) continue;
        drawTree(QPointF(x, y), rnd(30, 52));
        ++placed;
    }

    // 5. затемнение к краям (виньетка)
    QRadialGradient vignette(QPointF(w / 2.0, h / 2.0), std::max(w, h) * 0.75);
    vignette.setColorAt(0.55, QColor(0, 0, 0, 0));
    vignette.setColorAt(1.0, QColor(0, 0, 0, 120));
    p.fillRect(QRect(0, 0, w, h), vignette);
}

// Тёмный злобный фон для боя с боссом (рисуется один раз)
void GameWidget::rebuildBossBackground() {
    const qreal dpr = devicePixelRatioF();
    m_bossBackground = QPixmap((size() * dpr).expandedTo(QSize(1, 1)));
    m_bossBackground.setDevicePixelRatio(dpr);

    QPainter p(&m_bossBackground);
    p.setRenderHint(QPainter::Antialiasing);

    QRandomGenerator rng(666);
    auto rnd = [&rng](int lo, int hi) { return rng.bounded(lo, hi); };   // [lo, hi)

    const int w = std::max(width(), 1);
    const int h = std::max(height(), 1);

    // 1. выжженная земля
    QLinearGradient ground(0, 0, 0, h);
    ground.setColorAt(0.0, QColor(34, 10, 18));
    ground.setColorAt(1.0, QColor(14, 5, 10));
    p.fillRect(QRect(0, 0, w, h), ground);

    // 2. тёмные и багровые пятна
    p.setPen(Qt::NoPen);
    for (int i = 0; i < 36; ++i) {
        p.setBrush(QColor(50 + rnd(0, 40), 6 + rnd(0, 8), 14 + rnd(0, 14), 55));
        p.drawEllipse(QPointF(rnd(0, w), rnd(0, h)), 40.0 + rnd(0, 90), 30.0 + rnd(0, 60));
    }

    // 3. трещины в земле с красным свечением
    p.setBrush(Qt::NoBrush);
    for (int i = 0; i < 14; ++i) {
        QPointF c(rnd(0, w), rnd(0, h));
        double angle = rnd(0, 628) / 100.0;
        QPainterPath crack(c);
        for (int s = 0; s < 7; ++s) {
            angle += rnd(-60, 61) / 100.0;
            c += QPointF(std::cos(angle), std::sin(angle)) * rnd(25, 60);
            crack.lineTo(c);
        }
        p.setPen(QPen(QColor(255, 60, 20, 45), 9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(crack);
        p.setPen(QPen(QColor(255, 110, 40, 170), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(crack);
    }

    // 4. колючие чёрные заросли по краям (вместо деревьев)
    int placed = 0;
    for (int tries = 0; tries < 400 && placed < 16; ++tries) {
        const int x = rnd(0, w);
        const int y = rnd(0, h);
        const bool nearEdge = x < 120 || x > w - 120 || y < 100 || y > h - 100;
        if (!nearEdge) continue;

        const double r = rnd(26, 46);
        QPolygonF thorns;
        for (int k = 0; k < 18; ++k) {
            const double a = k * 3.14159265358979 / 9.0;
            const double rr = (k % 2 == 0) ? r : r * (0.5 + rnd(0, 20) / 100.0);
            thorns << QPointF(x + std::cos(a) * rr, y + std::sin(a) * rr);
        }
        p.setPen(QPen(QColor(70, 12, 20), 2));
        p.setBrush(QColor(8, 3, 6));
        p.drawPolygon(thorns);
        ++placed;
    }

    // 5. тлеющие угольки
    p.setPen(Qt::NoPen);
    for (int i = 0; i < 90; ++i) {
        p.setBrush(QColor(255, 120 + rnd(0, 80), 40, 90 + rnd(0, 120)));
        p.drawEllipse(QPointF(rnd(0, w), rnd(0, h)), 1.0 + rnd(0, 20) / 10.0, 1.0 + rnd(0, 20) / 10.0);
    }

    // 6. сильное затемнение к краям
    QRadialGradient vignette(QPointF(w / 2.0, h / 2.0), std::max(w, h) * 0.72);
    vignette.setColorAt(0.4, QColor(0, 0, 0, 0));
    vignette.setColorAt(1.0, QColor(0, 0, 0, 210));
    p.fillRect(QRect(0, 0, w, h), vignette);
}

void GameWidget::warmUp() {
    // Первое рисование текста каждым шрифтом заметно медленнее следующих, и из-за
    // этого игра могла "подвисать" при первом появлении надписей. Поэтому заранее
    // один раз рисуем все шрифты и готовим надписи обычных волн и босса.
    QPixmap tmp(320, 120);
    tmp.fill(Qt::transparent);
    {
        QPainter p(&tmp);
        const int sizes[] = {9, 10, 11, 13, 15, 16, 26, 36, 54, 72};
        for (int s : sizes) {
            QFont f = font();
            f.setPointSize(s);
            f.setBold(true);
            p.setFont(f);
            p.drawText(QRectF(0, 0, 320, 120), Qt::AlignCenter, "ВОЛНА БОСС Очки 0123456789 Abc");
        }
    }
    if (m_waves.isEndless())
        return;
    bannerFor(1, false, QString());
    bannerFor(2, false, noticeFor(2));
    bannerFor(3, false, noticeFor(3));
    bannerFor(4, true, noticeFor(4));
}

// Заранее готовые картинки, чтобы не считать градиенты на весь экран в каждом кадре:
// затемнённый лес для меню и красная рамка (вспышка при уроне).
void GameWidget::rebuildOverlays() {
    const qreal dpr = devicePixelRatioF();
    const int w = std::max(width(), 1);
    const int h = std::max(height(), 1);

    m_hurtVignette = QPixmap((QSizeF(w, h) * dpr).toSize());
    m_hurtVignette.setDevicePixelRatio(dpr);
    m_hurtVignette.fill(Qt::transparent);
    {
        QPainter vp(&m_hurtVignette);
        QRadialGradient g(QPointF(w / 2.0, h / 2.0), std::max(w, h) * 0.75);
        g.setColorAt(0.55, QColor(200, 0, 0, 0));
        g.setColorAt(1.0, QColor(200, 0, 0, 255));
        vp.fillRect(QRect(0, 0, w, h), g);
    }

    m_menuBackdrop = m_background.copy();
    {
        QPainter bp(&m_menuBackdrop);
        bp.fillRect(QRect(0, 0, w, h), QColor(0, 0, 0, 150));
    }
}

// Надпись "ВОЛНА N": белые буквы и чёрная скруглённая обводка.
// Готовится один раз и хранится, потом только выводится на экран.
const GameWidget::BannerImage& GameWidget::bannerFor(int wave, bool boss, const QString& notice) {
    const QString key = QString("%1|%2|%3").arg(wave).arg(boss ? 1 : 0).arg(notice);
    auto it = m_banners.find(key);
    if (it != m_banners.end())
        return it->second;

    const QString text = boss ? QString("БОСС") : QString("ВОЛНА %1").arg(wave);

    QFont title = font();
    title.setPointSize(72);
    title.setBold(true);
    title.setLetterSpacing(QFont::AbsoluteSpacing, 6);
    const QFontMetricsF fm(title);

    QFont sub = font();
    sub.setPointSize(26);
    sub.setBold(true);
    const QFontMetricsF sfm(sub);

    const double margin = 24.0;
    const double textW = fm.horizontalAdvance(text);
    const double subW = notice.isEmpty() ? 0.0 : sfm.horizontalAdvance(notice);
    const double contentW = std::max(textW, subW);
    const double w = contentW + 2 * margin;
    const double h = fm.height() + (notice.isEmpty() ? 0.0 : sfm.height() + 10.0) + 2 * margin;

    BannerImage image;
    const qreal dpr = devicePixelRatioF();
    image.pixmap = QPixmap(QSizeF(w * dpr, h * dpr).toSize());
    image.pixmap.setDevicePixelRatio(dpr);
    image.pixmap.fill(Qt::transparent);
    image.pos = QPointF((width() - w) / 2.0, height() / 3.0 - h / 2.0);

    {
        QPainter lp(&image.pixmap);
        lp.setRenderHint(QPainter::Antialiasing);
        lp.setRenderHint(QPainter::TextAntialiasing);

        // обводка: чёрный текст, сдвинутый по кругу, получается скруглённой
        auto outlined = [&lp](const QString& s, const QFont& f, const QPointF& base) {
            lp.setFont(f);
            lp.setPen(Qt::black);
            for (int i = 0; i < 16; ++i) {
                const double a = i * 2.0 * kPi / 16.0;
                lp.drawText(base + QPointF(std::cos(a) * 5.0, std::sin(a) * 5.0), s);
            }
            lp.setPen(Qt::white);
            lp.drawText(base, s);
        };

        outlined(text, title, QPointF(margin + (contentW - textW) / 2.0, margin + fm.ascent()));
        if (!notice.isEmpty())
            outlined(notice, sub, QPointF(margin + (contentW - subW) / 2.0,
                                          margin + fm.height() + 10.0 + sfm.ascent()));
    }

    return m_banners.emplace(key, std::move(image)).first->second;
}

void GameWidget::drawBanner(QPainter& p) {
    // надпись показывается только перед волной
    if (m_waves.state() != WaveManager::State::Banner)
        return;

    const BannerImage& banner = bannerFor(m_waves.wave(), m_waves.isBossWave(), m_weaponNotice);
    p.save();
    p.setOpacity(m_waves.bannerOpacity());
    p.drawPixmap(banner.pos, banner.pixmap);
    p.restore();
}

void GameWidget::drawCentered(QPainter& p, const QString& text, double y, int pointSize,
                              const QColor& color, bool bold) const {
    QFont f = p.font();
    f.setPointSize(pointSize);
    f.setBold(bold);
    p.setFont(f);
    p.setPen(color);
    p.drawText(QRectF(0, y, width(), pointSize * 2.4), Qt::AlignCenter, text);
}

void GameWidget::drawDecor(QPainter& p) const {
    static const QColor colors[5] = {
        QColor(80, 200, 255), QColor(255, 120, 70), QColor(170, 110, 230),
        QColor(255, 210, 70), QColor(255, 70, 50)
    };
    for (const Decor& d : m_decor) {
        QColor line = colors[d.kind];
        line.setAlpha(130);
        QColor fill = colors[d.kind];
        fill.setAlpha(45);
        p.setPen(QPen(line, 2.5, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
        p.setBrush(fill);
        switch (d.kind) {
        case 0:  p.drawEllipse(d.pos, d.size, d.size); break;
        case 1:  p.drawPolygon(regularPolygon(d.pos, d.size * 1.2, 3, d.rot)); break;
        case 2:  p.drawPolygon(regularPolygon(d.pos, d.size * 1.2, 4, d.rot + kPi / 4)); break;
        case 3:  p.drawPolygon(starPolygon(d.pos, d.size * 1.3, d.rot)); break;
        default: p.drawPolygon(regularPolygon(d.pos, d.size * 1.3, 6, d.rot)); break;
        }
    }
}

void GameWidget::drawMenuBackdrop(QPainter& p) {
    if (m_menuBackdrop.isNull()) {
        if (m_background.isNull())
            rebuildBackground();
        rebuildOverlays();
    }
    p.drawPixmap(0, 0, m_menuBackdrop);      // лес уже затемнён заранее
    drawDecor(p);
}

void GameWidget::drawMainMenu(QPainter& p) {
    // заголовок игры
    QFont title = font();
    title.setPointSize(54);
    title.setBold(true);
    title.setLetterSpacing(QFont::AbsoluteSpacing, 6);
    p.setFont(title);
    const QRectF titleRect(0, height() * 0.07, width(), 84);
    p.setPen(QColor(0, 0, 0, 190));
    p.drawText(titleRect.translated(4, 4), Qt::AlignCenter, "GEOMETRIC GUN");
    p.setPen(QColor(255, 235, 170));
    p.drawText(titleRect, Qt::AlignCenter, "GEOMETRIC GUN");
    drawCentered(p, "2D-шутер на геометрических фигурах", titleRect.bottom() - 4, 13,
                 QColor(255, 255, 255, 170));

    m_mainMenu.setCompact(height() < 700);   // в невысоком окне пункты чуть ниже, чтобы всё влезло
    const double top = std::max(170.0, height() * 0.27);
    m_mainMenu.layout(QSizeF(size()), top);
    m_mainMenu.draw(p, m_menuTime);

    // подсказка к выбранному пункту
    drawCentered(p, m_mainMenu.selectedHint(), top + m_mainMenu.height() + 20, 12,
                 QColor(255, 235, 170, 210));

    // рекорды
    drawCentered(p, QString("Рекорд (игра): %1      Рекорд (бесконечный): %2")
                        .arg(recordText(0)).arg(recordText(1)),
                 height() - (height() < 700 ? 34 : 52), 11, QColor(255, 255, 255, 170), true);
}

void GameWidget::drawPauseMenu(QPainter& p) {
    p.fillRect(rect(), QColor(0, 0, 0, 170));
    drawCentered(p, "ПАУЗА", height() * 0.14, 40, Qt::white, true);
    const double top = std::max(160.0, (height() - m_pauseMenu.height()) / 2.0);
    m_pauseMenu.layout(QSizeF(size()), top);
    m_pauseMenu.draw(p, m_menuTime);
    drawCentered(p, "Esc - продолжить", height() - 52, 11, QColor(255, 255, 255, 150));
}

void GameWidget::drawSettingsMenu(QPainter& p) {
    if (m_settingsReturn == Screen::Paused)
        p.fillRect(rect(), QColor(0, 0, 0, 190));       // поверх замершей игры

    static const char* const titles[4] = {"НАСТРОЙКИ", "ВИДЕО", "ЗВУК", "УПРАВЛЕНИЕ"};
    drawCentered(p, titles[static_cast<int>(m_settingsPage)], height() * 0.1, 36, Qt::white, true);

    Menu* menu = settingsMenu();
    const double top = std::max(140.0, (height() - menu->height()) / 2.0 + 20.0);
    menu->layout(QSizeF(size()), top);
    menu->draw(p, m_menuTime);

    const double below = top + menu->height() + 20;
    drawCentered(p, menu->selectedHint(), below, 12, QColor(255, 235, 170, 210));

    if (m_settingsPage == SettingsPage::Controls)
        drawCentered(p, "Стрелки тоже двигают героя. Оружие: клавиши 1-4. Пауза: Esc.",
                     below + 30, 11, QColor(255, 255, 255, 150));
    if (m_settingsPage == SettingsPage::Audio && !m_audio.isAvailable())
        drawCentered(p, "Звук недоступен: в Qt не установлен модуль Multimedia",
                     below + 30, 11, QColor(255, 120, 110), true);

    drawCentered(p, "Esc - назад", height() - 52, 11, QColor(255, 255, 255, 150));
}

void GameWidget::drawAboutScreen(QPainter& p) {
    struct Row { QString title; QString text; };
    const std::vector<Row> rows = {
        {"Тема", "Разработка компьютерной игры в жанре 2D-шутера с применением объектно-ориентированного программирования на C++ / Qt 6."},
        {"Актуальность", "Игровая индустрия активно развивается, а шутер объединяет графику, управление объектами, искусственный интеллект врагов и систему волн, поэтому хорошо подходит для освоения ООП на практике."},
        {"Цель", "Разработать игру-шутер с волнами врагов, оружием и боссом, используя принципы ООП и средства Qt."},
        {"Задачи", "1) изучить особенности жанра и средства Qt;\n2) спроектировать иерархию классов врагов, оружия и снарядов;\n3) реализовать стрельбу, волны врагов, босса и столкновения;\n4) создать меню, настройки, сохранение рекордов и звук;\n5) протестировать игру."},
        {"Объект исследования", "Процесс разработки компьютерных игр."},
        {"Предмет исследования", "Методы и средства ООП в C++ / Qt для создания игры-шутера."},
    };
    const QString footer1 = "Geometric Gun — шутер на геометрических фигурах: три волны врагов и финальный босс или бесконечный режим.";
    const QString footer2 = "Побеждайте треугольники, квадраты и звёзды, открывайте новое оружие (клавиши 1-4) и не дайте боссу вас уничтожить.";
    const QString footer3 = "Вся графика нарисована кодом; звуки создаются скриптом tools/make_sounds.py.";

    // затемнение и панель
    const double panelW = std::min(width() - 40.0, 1100.0);
    const double labelW = std::min(210.0, panelW * 0.22);
    const double pad = 28.0;
    const double textW = panelW - pad * 2 - labelW - 16.0;
    const bool compact = height() < 700;
    const int bodySize = compact ? 10 : 12;

    QFont body = font();
    body.setPointSize(bodySize);
    QFont bold = body;
    bold.setBold(true);
    const QFontMetricsF fm(body);

    // считаем высоту каждой строки заранее
    std::vector<double> heights;
    double rowsH = 0.0;
    for (const Row& r : rows) {
        const QRectF b = fm.boundingRect(QRectF(0, 0, textW, 10000), Qt::TextWordWrap, r.text);
        const double h = std::max(b.height(), fm.height());
        heights.push_back(h);
        rowsH += h + (compact ? 6.0 : 10.0);
    }
    const double footerW = panelW - pad * 2;
    double footerH = 0.0;
    for (const QString& s : {footer1, footer2, footer3})
        footerH += fm.boundingRect(QRectF(0, 0, footerW, 10000), Qt::TextWordWrap | Qt::AlignHCenter, s).height() + 6.0;

    const double titleH = compact ? 46.0 : 62.0;
    const double btnH = compact ? 44.0 : 52.0;
    const double panelH = pad + titleH + rowsH + 12.0 + footerH + 14.0 + btnH + pad;
    const QRectF panel((width() - panelW) / 2.0, std::max(10.0, (height() - panelH) / 2.0 - 14.0), panelW, panelH);

    p.setPen(QPen(QColor(255, 225, 140, 150), 2.0));
    p.setBrush(QColor(10, 10, 20, 215));
    p.drawRoundedRect(panel, 16, 16);

    // заголовок
    QFont tf = font();
    tf.setPointSize(compact ? 24 : 30);
    tf.setBold(true);
    tf.setLetterSpacing(QFont::AbsoluteSpacing, 3);
    p.setFont(tf);
    p.setPen(QColor(255, 235, 170));
    p.drawText(QRectF(panel.left(), panel.top() + pad * 0.5, panel.width(), titleH), Qt::AlignCenter, "ОБ ИГРЕ");

    // строки: слева название (золотое), справа текст
    double y = panel.top() + pad + titleH;
    for (size_t i = 0; i < rows.size(); ++i) {
        p.setFont(bold);
        p.setPen(QColor(255, 210, 110));
        p.drawText(QRectF(panel.left() + pad, y, labelW, heights[i] + 4), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
                   rows[i].title);
        p.setFont(body);
        p.setPen(QColor(255, 255, 255, 225));
        p.drawText(QRectF(panel.left() + pad + labelW + 16.0, y, textW, heights[i] + 4),
                   Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, rows[i].text);
        y += heights[i] + (compact ? 6.0 : 10.0);
    }

    // итоговые строки по центру
    y += 12.0;
    p.setFont(body);
    p.setPen(QColor(255, 235, 170, 230));
    for (const QString& s : {footer1, footer2, footer3}) {
        const QRectF r(panel.left() + pad, y, footerW, 10000);
        const double h = fm.boundingRect(r, Qt::TextWordWrap | Qt::AlignHCenter, s).height();
        p.drawText(QRectF(r.left(), y, r.width(), h + 2), Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, s);
        y += h + 6.0;
    }

    // кнопка "Назад" на всю ширину панели
    m_aboutMenu.setItemWidth(footerW);
    m_aboutMenu.setCompact(compact);
    m_aboutMenu.layout(QSizeF(size()), panel.bottom() - pad - btnH);
    m_aboutMenu.draw(p, m_menuTime);

    drawCentered(p, "Enter / Esc / ПКМ - назад", panel.bottom() + 10, 11, QColor(255, 255, 255, 150));
}

void GameWidget::drawEndMenu(QPainter& p) {
    p.fillRect(rect(), QColor(0, 0, 0, 165));

    const bool won = !m_gameOver;
    drawCentered(p, won ? "ПОБЕДА!" : "ИГРА ОКОНЧЕНА", height() * 0.12, 40,
                 won ? QColor(255, 225, 120) : Qt::white, true);

    QString details = QString("%1: %2 очков").arg(heroName()).arg(m_score);
    if (m_mode == GameMode::Endless)
        details += QString("   (волна %1)").arg(m_waves.wave());
    drawCentered(p, details, height() * 0.12 + 76, 17, Qt::white);

    if (m_newRecord)
        drawCentered(p, "НОВЫЙ РЕКОРД!", height() * 0.12 + 118, 20, QColor(255, 210, 70), true);

    const int index = (m_mode == GameMode::Endless) ? 1 : 0;
    drawCentered(p, QString("Рекорд: %1").arg(recordText(index)), height() * 0.12 + 160, 12,
                 QColor(255, 255, 255, 170));

    const double top = std::max(height() * 0.5, 250.0);
    m_endMenu.layout(QSizeF(size()), top);
    m_endMenu.draw(p, m_menuTime);
}

void GameWidget::drawScreenEffects(QPainter& p) const {
    if (!m_settings.effects)
        return;

    // красная рамка при уроне и когда здоровья мало (готовая картинка, а не градиент в каждом кадре)
    double a = 0.0;
    if (m_hurtFlash > 0.0)
        a = m_hurtFlash / 0.4 * 0.6;
    if (m_player->isAlive() && m_player->hp() <= 30)
        a = std::max(a, 0.18 + 0.12 * std::sin(m_pulse * 6.0));
    if (a > 0.01 && !m_hurtVignette.isNull()) {
        p.setOpacity(std::min(1.0, a));
        p.drawPixmap(0, 0, m_hurtVignette);
        p.setOpacity(1.0);
    }

    // белая вспышка, когда босс побеждён
    if (m_whiteFlash > 0.0)
        p.fillRect(rect(), QColor(255, 255, 255, static_cast<int>(255 * (m_whiteFlash / 0.6) * 0.8)));
}

void GameWidget::drawHotbar(QPainter& p) const {
    static const QColor colors[4] = {
        QColor(205, 205, 212), QColor(145, 92, 46), QColor(90, 230, 255), QColor(190, 110, 255)
    };
    const double box = 34.0;
    const double gap = 4.0;
    const double x0 = width() - 16.0 - 4 * box - 3 * gap;

    QFont f = p.font();
    f.setBold(true);
    f.setPointSize(11);
    p.setFont(f);

    for (int i = 0; i < 4; ++i) {
        const bool unlocked = (i + 1) <= m_unlockedWeapons;
        const bool current = (i + 1) == m_currentWeapon;
        const QRectF r(x0 + i * (box + gap), 16, box, box);

        p.setPen(QPen(current ? QColor(255, 225, 140) : QColor(255, 255, 255, 70), current ? 2.5 : 1.5));
        p.setBrush(QColor(0, 0, 0, unlocked ? 160 : 90));
        p.drawRoundedRect(r, 7, 7);

        if (unlocked) {
            p.setPen(Qt::NoPen);
            p.setBrush(colors[i]);
            p.drawRoundedRect(QRectF(r.left() + 6, r.bottom() - 9, box - 12, 4), 2, 2);
        }
        p.setPen(unlocked ? Qt::white : QColor(255, 255, 255, 70));
        p.drawText(r.adjusted(0, -4, 0, -4), Qt::AlignCenter, QString::number(i + 1));
    }
}

void GameWidget::drawFps(QPainter& p) const {
    if (!m_settings.showFps)
        return;
    QFont f = p.font();
    f.setBold(true);
    f.setPointSize(10);
    p.setFont(f);
    p.setPen(QColor(255, 255, 255, 190));
    const bool inGame = (m_screen == Screen::Playing || m_screen == Screen::Paused ||
                         (m_screen == Screen::Settings && m_settingsReturn == Screen::Paused));
    p.drawText(QRectF(0, inGame ? 56 : 12, width() - 16, 20), Qt::AlignRight | Qt::AlignVCenter,
               QString("FPS: %1").arg(m_fps));
}

void GameWidget::drawHud(QPainter& p) const {
    const QRectF bar(16, 16, 240, 22);
    const double ratio = static_cast<double>(m_player->hp()) / m_player->maxHp();

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 150));                          // рамка-подложка
    p.drawRoundedRect(bar.adjusted(-3, -3, 3, 3), 9, 9);
    p.setBrush(QColor(90, 30, 30));                            // потерянное здоровье
    p.drawRoundedRect(bar, 7, 7);
    if (ratio > 0.0) {
        p.setBrush(QColor(60, 210, 90));                       // зелёная полоса
        p.drawRoundedRect(QRectF(bar.left(), bar.top(), bar.width() * ratio, bar.height()), 7, 7);
    }

    QFont f = p.font();
    f.setBold(true);
    f.setPointSize(9);
    p.setFont(f);
    p.setPen(Qt::white);
    p.drawText(bar, Qt::AlignCenter,
               QString("%1 / %2").arg(m_player->hp()).arg(m_player->maxHp()));

    // очки, волна, сколько врагов осталось
    p.drawText(QPointF(18, 64), QString("Очки: %1").arg(m_score));
    int weaponY = 108;
    if (m_waves.isBossWave()) {
        p.drawText(QPointF(18, 86), "Финальный босс");
    } else {
        const QString waveText = (m_mode == GameMode::Endless)
            ? QString("Волна: %1").arg(m_waves.wave())
            : QString("Волна: %1 / %2").arg(m_waves.wave()).arg(WaveManager::waveCount());
        p.drawText(QPointF(18, 86), waveText);
        p.drawText(QPointF(18, 108), QString("Врагов осталось: %1")
                                         .arg(m_waves.enemiesLeft(static_cast<int>(m_enemies.size()))));
        weaponY = 130;
    }

    // оружие и патроны
    const Weapon& weapon = m_player->weapon();
    QString weaponText = QString("%1:  %2 / %3")
                             .arg(weapon.name()).arg(weapon.ammo()).arg(weapon.magazineSize());
    if (weapon.isReloading())
        weaponText += "   (перезарядка...)";
    p.drawText(QPointF(18, weaponY), weaponText);

    // полоска перезарядки под героем
    if (m_player->isAlive() && weapon.isReloading()) {
        const QRectF rb(m_player->pos().x() - 24, m_player->pos().y() + m_player->radius() + 12, 48, 6);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 150));
        p.drawRoundedRect(rb.adjusted(-2, -2, 2, 2), 4, 4);
        p.setBrush(QColor(255, 200, 60));
        p.drawRoundedRect(QRectF(rb.left(), rb.top(), rb.width() * weapon.reloadProgress(), rb.height()), 3, 3);
    }

    // имя героя над ним
    if (m_player->isAlive()) {
        QFont nf = p.font();
        nf.setPointSize(10);
        p.setFont(nf);
        const QRectF nameRect(m_player->pos().x() - 90, m_player->pos().y() - m_player->radius() - 34, 180, 20);
        p.setPen(QColor(0, 0, 0, 170));
        p.drawText(nameRect.translated(1, 1), Qt::AlignCenter, heroName());
        p.setPen(QColor(255, 255, 255, 230));
        p.drawText(nameRect, Qt::AlignCenter, heroName());
    }

    // подсказка по управлению (клавиша перезарядки берётся из настроек)
    QFont hf = p.font();
    hf.setPointSize(9);
    hf.setBold(false);
    p.setFont(hf);
    p.setPen(QColor(255, 255, 255, 110));
    p.drawText(QPointF(16, height() - 10),
               QString("Esc - пауза    %1 - перезарядка    1-4 - оружие").arg(keyName(m_settings.keys[4])));
}

// Здоровье босса: широкая полоса внизу экрана
void GameWidget::drawBossBar(QPainter& p) const {
    if (!m_boss)
        return;

    const QRectF bar(60, height() - 50, width() - 120, 24);
    const double ratio = std::clamp(static_cast<double>(m_boss->hp()) / m_boss->maxHp(), 0.0, 1.0);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 180));
    p.drawRoundedRect(bar.adjusted(-4, -4, 4, 4), 10, 10);
    p.setBrush(QColor(60, 15, 20));
    p.drawRoundedRect(bar, 7, 7);

    QLinearGradient fill(bar.topLeft(), bar.topRight());
    fill.setColorAt(0.0, QColor(200, 30, 40));
    fill.setColorAt(1.0, QColor(255, 110, 60));
    p.setBrush(fill);
    p.drawRoundedRect(QRectF(bar.left(), bar.top(), bar.width() * ratio, bar.height()), 7, 7);

    // отметка половины здоровья: тут босс падает
    p.setPen(QPen(QColor(255, 255, 255, 140), 2));
    p.drawLine(QPointF(bar.center().x(), bar.top()), QPointF(bar.center().x(), bar.bottom()));

    QFont f = p.font();
    f.setBold(true);
    f.setPointSize(11);
    p.setFont(f);
    p.setPen(Qt::white);
    p.drawText(QRectF(bar.left(), bar.top() - 28, bar.width(), 22), Qt::AlignCenter, "ФИНАЛЬНЫЙ БОСС");
}

// Мир игры: поле, враги, пули, эффекты и поверх них HUD
void GameWidget::drawWorld(QPainter& p) {
    p.save();
    if (m_shake > 0.0 && m_settings.screenShake) {       // дрожание экрана
        const double mag = 14.0 * std::min(1.0, m_shake / 0.5);
        QRandomGenerator* rng = QRandomGenerator::global();
        p.translate((rng->generateDouble() - 0.5) * 2.0 * mag,
                    (rng->generateDouble() - 0.5) * 2.0 * mag);
    }

    if (m_bossFade < 1.0) {                              // когда фон босса полностью виден, лес не нужен
        if (m_background.isNull())
            rebuildBackground();
        p.drawPixmap(0, 0, m_background);
    }
    if (m_bossFade > 0.0) {                              // плавный переход к тёмному фону босса
        if (m_bossBackground.isNull())
            rebuildBossBackground();
        p.setOpacity(m_bossFade);
        p.drawPixmap(0, 0, m_bossBackground);
        p.setOpacity(1.0);
    }
    if (m_boss && m_boss->isEnraged())                   // злой босс: красное мерцание по всему полю
        p.fillRect(rect(), QColor(140, 0, 0, static_cast<int>(28 + 18 * std::sin(m_pulse * 4.0))));

    for (const auto& beam : m_beams)
        beam->draw(p);
    for (const auto& pickup : m_pickups)
        pickup->draw(p);
    for (const auto& enemy : m_enemies)
        enemy->draw(p);
    for (const auto& bullet : m_bullets)
        bullet->draw(p);
    if (m_player->isAlive())
        m_player->draw(p);
    m_particles.draw(p);
    for (const auto& effect : m_effects)
        effect->draw(p);
    p.restore();

    drawScreenEffects(p);
    drawHud(p);
    drawHotbar(p);
    drawBossBar(p);
    drawBanner(p);
}

void GameWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    p.fillRect(rect(), Qt::black);

    const bool menuBackdrop = (m_screen == Screen::MainMenu) || (m_screen == Screen::About) ||
                              (m_screen == Screen::Settings && m_settingsReturn == Screen::MainMenu);
    if (menuBackdrop) {
        drawMenuBackdrop(p);
        if (m_screen == Screen::MainMenu)
            drawMainMenu(p);
        else if (m_screen == Screen::About)
            drawAboutScreen(p);
        else
            drawSettingsMenu(p);
        drawFps(p);
        return;
    }

    drawWorld(p);
    if (m_screen == Screen::Paused)
        drawPauseMenu(p);
    else if (m_screen == Screen::Settings)
        drawSettingsMenu(p);
    else if (isFinished())
        drawEndMenu(p);
    drawFps(p);
}

void GameWidget::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    m_banners.clear();           // надписи рассчитаны на старый размер окна
    rebuildBackground();
    rebuildBossBackground();
    rebuildOverlays();
    if (m_player && !m_waves.isEndless())
        warmUp();
}

// ============================ ввод ============================

void GameWidget::keyPressEvent(QKeyEvent* e) {
    const int key = e->key();

    // ждём новую клавишу для выбранного действия (настройки -> управление)
    if (m_bindingAction >= 0) {
        if (key == Qt::Key_Escape) {
            m_bindingAction = -1;
            return;
        }
        if (e->isAutoRepeat())
            return;
        const int bound = bindableKey(e);
        for (int i = 0; i < 5; ++i) {                   // если клавиша уже занята - меняем действия местами
            if (i != m_bindingAction && m_settings.keys[i] == bound)
                m_settings.keys[i] = m_settings.keys[m_bindingAction];
        }
        m_settings.keys[m_bindingAction] = bound;
        m_settings.save();
        m_bindingAction = -1;
        m_audio.play(Sound::UiClick);
        return;
    }

    if (key == Qt::Key_Escape) {
        handleEscape();
        return;
    }

    // меню (главное, пауза, настройки, конец игры)
    if (Menu* menu = activeMenu()) {
        if (key == Qt::Key_Up) { menu->moveSelection(-1); m_audio.play(Sound::UiMove); return; }
        if (key == Qt::Key_Down) { menu->moveSelection(1); m_audio.play(Sound::UiMove); return; }
        if (key == Qt::Key_Left) { if (menu->adjust(-1)) return; }
        if (key == Qt::Key_Right) { if (menu->adjust(1)) return; }
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            m_audio.play(Sound::UiClick);
            menu->activateSelected();
            return;
        }
        if (key == Qt::Key_Backspace) {
            if (menu->backspace())
                m_settings.save();
            return;
        }
        if (key == Qt::Key_Space && !menu->selectedIsTextField()) {
            m_audio.play(Sound::UiClick);
            menu->activateSelected();
            return;
        }
        if (menu->typeText(e->text()))
            m_settings.save();               // имя героя сохраняется сразу
        return;
    }

    // игра
    m_keys.insert(key);
    // Запоминаем и аппаратный код клавиши, чтобы WASD и R работали и на русской раскладке
    // (на Windows коды букв совпадают с Qt::Key_W и т.д.)
    const int vk = static_cast<int>(e->nativeVirtualKey());
    m_keys.insert(vk);

    if (!e->isAutoRepeat() && (key == m_settings.keys[4] || vk == m_settings.keys[4]))
        m_player->reload();

    // выбор оружия: 1-4 (только те, что уже открыты)
    if (key >= Qt::Key_1 && key <= Qt::Key_4) {
        const int index = key - Qt::Key_0;
        if (index <= m_unlockedWeapons && index != m_currentWeapon)
            equipWeapon(index);
    }
}

void GameWidget::keyReleaseEvent(QKeyEvent* e) {
    if (e->isAutoRepeat()) return;
    m_keys.remove(e->key());
    m_keys.remove(static_cast<int>(e->nativeVirtualKey()));
}

void GameWidget::focusOutEvent(QFocusEvent*) {
    m_keys.clear();
    m_shooting = false;
    if (m_screen == Screen::Playing && !isFinished())
        pauseGame();                         // окно потеряло фокус - ставим на паузу
}

void GameWidget::mouseMoveEvent(QMouseEvent* e) {
    m_mousePos = e->position();
    if (Menu* menu = activeMenu()) {
        if (menu->mouseMove(e->position(), e->buttons().testFlag(Qt::LeftButton)))
            m_audio.play(Sound::UiMove, 0.6);
    }
}

void GameWidget::mousePressEvent(QMouseEvent* e) {
    m_mousePos = e->position();
    if (e->button() == Qt::RightButton && (m_screen == Screen::About || m_screen == Screen::Settings)) {
        handleEscape();                       // правая кнопка мыши - назад
        m_audio.play(Sound::UiClick);
        return;
    }
    if (Menu* menu = activeMenu()) {
        if (e->button() == Qt::LeftButton && menu->mousePress(e->position()))
            m_audio.play(Sound::UiClick);
        return;
    }
    if (e->button() == Qt::LeftButton)
        m_shooting = true;
}

void GameWidget::mouseReleaseEvent(QMouseEvent* e) {
    if (Menu* menu = activeMenu())
        menu->mouseRelease();
    if (e->button() == Qt::LeftButton)
        m_shooting = false;
}
