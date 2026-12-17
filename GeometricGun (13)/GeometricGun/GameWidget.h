#pragma once
#include <QElapsedTimer>
#include <QPixmap>
#include <QSet>
#include <QString>
#include <QTimer>
#include <QWidget>
#include <map>
#include <memory>
#include <vector>
#include "AudioManager.h"
#include "BossEnemy.h"
#include "Enemy.h"
#include "Explosion.h"
#include "GameSettings.h"
#include "HealthPickup.h"
#include "LaserBeam.h"
#include "Menu.h"
#include "Particles.h"
#include "Player.h"
#include "Projectile.h"
#include "WaveManager.h"

// Режим игры: обычная (3 волны и босс) или бесконечная
enum class GameMode { Campaign, Endless };

// Окно игры: меню, игровой цикл, ввод, звук, отрисовка и правила игры.
class GameWidget : public QWidget {
    Q_OBJECT
public:
    explicit GameWidget(QWidget* parent = nullptr);
    bool wantsFullscreen() const { return m_settings.fullscreen; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private slots:
    void tick();   // один кадр

private:
    enum class Screen { MainMenu, Settings, About, Playing, Paused };
    enum class SettingsPage { Root, Video, Audio, Controls };

    struct Decor {            // плавающая фигура на фоне меню
        QPointF pos;
        QPointF vel;
        double size;
        double rot;
        double rotSpeed;
        int kind;
    };
    struct BannerImage {      // готовая картинка надписи "ВОЛНА N"
        QPixmap pixmap;
        QPointF pos;
    };

    // --- экраны и меню ---
    void buildMenus();
    Menu* activeMenu();
    Menu* settingsMenu();
    void startGame(GameMode mode);
    void goToMainMenu();
    void pauseGame();
    void resumeGame();
    void openSettings(Screen from);
    void openSettingsPage(SettingsPage page);
    void openAbout();
    void handleEscape();
    void finishRun();                  // конец игры: запись рекорда
    QString heroName() const;
    QString recordText(int index) const;

    // --- настройки ---
    void applyFpsLimit();
    void applyAudioVolumes();
    void previewSfx();                 // короткий звук при движении ползунка громкости
    void updateMusic();                // какая музыка должна играть сейчас
    QString keyName(int key) const;
    int bindableKey(const QKeyEvent* event) const;

    // --- игра ---
    bool keyDown(int key) const { return m_keys.contains(key); }
    bool isFinished() const;           // игра окончена (поражение или победа)
    void restartGame();
    void spawnEnemy(EnemyKind kind);   // с края экрана
    void spawnEnemyAt(EnemyKind kind, const QPointF& pos);
    void spawnBoss();
    void giveWeaponForWave(int wave);  // новое оружие с новой волной
    void equipWeapon(int index);
    void onEnemyKilled(const Enemy& enemy);
    void explode(Projectile& shell);   // взрыв плазмы по площади
    void separateEnemies();            // чтобы враги не слипались в одну точку
    void handleCollisions();           // пули, лучи, враги, аптечки
    void updateDecor(double dt);

    // --- эффекты ---
    void fxBurst(const QPointF& pos, const QColor& color, int count, double speed,
                 double size, double life);
    void addShake(double seconds);

    // --- рисование ---
    void rebuildBackground();          // лес
    void rebuildBossBackground();      // тёмный злобный фон для босса
    void rebuildOverlays();            // готовые картинки: затемнённый фон меню, красная рамка
    void warmUp();                     // "разогрев": шрифты и надписи готовятся заранее
    const BannerImage& bannerFor(int wave, bool boss, const QString& notice);
    void drawWorld(QPainter& p);
    void drawMenuBackdrop(QPainter& p);
    void drawDecor(QPainter& p) const;
    void drawMainMenu(QPainter& p);
    void drawPauseMenu(QPainter& p);
    void drawSettingsMenu(QPainter& p);
    void drawAboutScreen(QPainter& p);
    void drawEndMenu(QPainter& p);
    void drawScreenEffects(QPainter& p) const;   // красная рамка при уроне, белая вспышка при победе
    void drawHud(QPainter& p) const;
    void drawHotbar(QPainter& p) const;
    void drawFps(QPainter& p) const;
    void drawBossBar(QPainter& p) const;
    void drawBanner(QPainter& p);
    void drawCentered(QPainter& p, const QString& text, double y, int pointSize,
                      const QColor& color, bool bold = false) const;

    QTimer m_timer;
    QElapsedTimer m_clock;
    QSet<int> m_keys;
    bool m_shooting = false;
    QPointF m_mousePos{500, 300};
    QPixmap m_background;
    QPixmap m_bossBackground;
    QPixmap m_menuBackdrop;
    QPixmap m_hurtVignette;
    std::map<QString, BannerImage> m_banners;

    // экраны
    GameSettings m_settings;
    AudioManager m_audio;
    Screen m_screen = Screen::MainMenu;
    Screen m_settingsReturn = Screen::MainMenu;
    SettingsPage m_settingsPage = SettingsPage::Root;
    GameMode m_mode = GameMode::Campaign;
    Menu m_mainMenu;
    Menu m_pauseMenu;
    Menu m_settingsMenu;     // главная страница настроек
    Menu m_videoMenu;
    Menu m_audioMenu;
    Menu m_controlsMenu;
    Menu m_aboutMenu;
    Menu m_endMenu;
    int m_bindingAction = -1;      // какое действие сейчас переназначается (-1 - никакое)
    std::vector<Decor> m_decor;
    double m_menuTime = 0.0;
    double m_lastPreview = -1.0;

    // игровые объекты
    std::unique_ptr<Player> m_player;
    std::vector<std::unique_ptr<Projectile>> m_bullets;
    std::vector<std::unique_ptr<Enemy>> m_enemies;
    std::vector<std::unique_ptr<HealthPickup>> m_pickups;
    std::vector<std::unique_ptr<LaserBeam>> m_beams;
    std::vector<std::unique_ptr<Explosion>> m_effects;
    ParticleSystem m_particles;
    WaveManager m_waves;

    BossEnemy* m_boss = nullptr;   // не владеет: сам босс лежит в m_enemies
    bool m_bossDying = false;      // босс побеждён, ждём конца эффектов
    double m_victoryDelay = 0.0;
    double m_bossFade = 0.0;       // 0 - лес, 1 - тёмный фон босса

    // эффекты экрана
    double m_shake = 0.0;
    double m_pulse = 0.0;
    double m_hurtFlash = 0.0;
    double m_whiteFlash = 0.0;

    // состояние партии
    int m_score = 0;
    bool m_gameOver = false;
    bool m_runFinished = false;
    bool m_newRecord = false;
    int m_weaponWave = 1;          // для какой волны уже выдано оружие
    int m_unlockedWeapons = 1;     // сколько видов оружия открыто (1..4)
    int m_currentWeapon = 1;
    QString m_weaponNotice;        // "Новое оружие: ..." под надписью волны
    WaveManager::State m_prevWaveState = WaveManager::State::Finished;
    bool m_wasReloading = false;

    // счётчик кадров
    int m_fpsFrames = 0;
    double m_fpsTimer = 0.0;
    int m_fps = 0;
};
