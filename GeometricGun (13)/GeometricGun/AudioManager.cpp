#include "AudioManager.h"

#ifdef HAVE_MULTIMEDIA

#include <QSoundEffect>
#include <QString>
#include <QUrl>
#include <algorithm>
#include <vector>

namespace {
struct SoundDef {
    const char* file;   // имя файла в папке sounds (встроен в программу)
    int voices;         // сколько копий (чтобы звук мог играть сам поверх себя)
    double gain;        // базовая громкость
};

// порядок как в enum Sound
const SoundDef kSounds[] = {
    {"pistol", 3, 0.80}, {"shotgun", 3, 0.90}, {"laser", 3, 0.70}, {"plasma", 3, 0.90},
    {"explosion", 3, 1.00}, {"hit", 4, 0.50}, {"shield", 3, 0.60}, {"die", 4, 0.60},
    {"hurt", 2, 0.90}, {"pickup", 2, 0.80}, {"reload", 2, 0.70}, {"enemy_shot", 4, 0.40},
    {"boss_land", 2, 1.00}, {"boss_dash", 2, 0.80}, {"laser_warn", 2, 0.60},
    {"laser_fire", 2, 0.80}, {"boss_ring", 2, 0.80}, {"boss_roar", 2, 0.90},
    {"wave_start", 1, 0.80}, {"ui_move", 2, 0.40}, {"ui_click", 2, 0.60},
    {"victory", 1, 0.90}, {"gameover", 1, 0.90},
};
constexpr int kSoundCount = static_cast<int>(sizeof(kSounds) / sizeof(kSounds[0]));
static_assert(kSoundCount == static_cast<int>(Sound::Count), "таблица звуков не совпадает с enum Sound");

const char* kMusicFiles[] = {nullptr, "music_menu", "music_game", "music_boss"};
const double kMusicGain[] = {0.0, 0.55, 0.50, 0.55};

QUrl resourceUrl(const char* name) {
    return QUrl(QString("qrc:/sounds/%1.wav").arg(name));
}
}

struct AudioManager::Impl {
    struct Bank {
        std::vector<std::unique_ptr<QSoundEffect>> voices;
        size_t next = 0;
        double gain = 1.0;
    };
    std::vector<Bank> banks;
    std::vector<std::unique_ptr<QSoundEffect>> music;   // индекс = номер Music
    Music current = Music::None;
    double master = 0.8;
    double musicVol = 0.5;
    double sfxVol = 0.8;
    bool ducked = false;

    void applyMusicVolume() {
        const int index = static_cast<int>(current);
        if (current == Music::None || !music[index])
            return;
        const double v = master * musicVol * kMusicGain[index] * (ducked ? 0.35 : 1.0);
        music[index]->setVolume(std::clamp(v, 0.0, 1.0));
    }
};

AudioManager::AudioManager() : m_impl(std::make_unique<Impl>()) {
    m_impl->banks.resize(kSoundCount);
    for (int i = 0; i < kSoundCount; ++i) {
        Impl::Bank& bank = m_impl->banks[i];
        bank.gain = kSounds[i].gain;
        for (int v = 0; v < kSounds[i].voices; ++v) {
            auto effect = std::make_unique<QSoundEffect>();
            effect->setSource(resourceUrl(kSounds[i].file));
            bank.voices.push_back(std::move(effect));
        }
    }

    m_impl->music.resize(4);
    for (int i = 1; i < 4; ++i) {
        auto effect = std::make_unique<QSoundEffect>();
        effect->setSource(resourceUrl(kMusicFiles[i]));
        effect->setLoopCount(QSoundEffect::Infinite);   // музыка играет по кругу
        m_impl->music[i] = std::move(effect);
    }
}

AudioManager::~AudioManager() = default;

bool AudioManager::isAvailable() const { return true; }

void AudioManager::setVolumes(int master, int music, int sfx) {
    m_impl->master = std::clamp(master, 0, 100) / 100.0;
    m_impl->musicVol = std::clamp(music, 0, 100) / 100.0;
    m_impl->sfxVol = std::clamp(sfx, 0, 100) / 100.0;
    m_impl->applyMusicVolume();
}

void AudioManager::play(Sound sound, double gain) {
    const int index = static_cast<int>(sound);
    if (index < 0 || index >= kSoundCount)
        return;
    Impl::Bank& bank = m_impl->banks[index];
    if (bank.voices.empty())
        return;

    const double volume = std::clamp(m_impl->master * m_impl->sfxVol * bank.gain * gain, 0.0, 1.0);
    if (volume <= 0.001)
        return;

    QSoundEffect& voice = *bank.voices[bank.next];
    bank.next = (bank.next + 1) % bank.voices.size();   // по кругу: следующий звук берёт другую копию
    voice.setVolume(volume);
    voice.play();
}

void AudioManager::playMusic(Music track) {
    if (track == m_impl->current)
        return;
    const int old = static_cast<int>(m_impl->current);
    if (m_impl->current != Music::None && m_impl->music[old])
        m_impl->music[old]->stop();

    m_impl->current = track;
    if (track == Music::None)
        return;
    m_impl->applyMusicVolume();
    m_impl->music[static_cast<int>(track)]->play();
}

void AudioManager::setMusicDucked(bool ducked) {
    if (m_impl->ducked == ducked)
        return;
    m_impl->ducked = ducked;
    m_impl->applyMusicVolume();
}

#else   // Qt Multimedia не найден: звука нет, все методы пустые

struct AudioManager::Impl {};

AudioManager::AudioManager() : m_impl(std::make_unique<Impl>()) {}
AudioManager::~AudioManager() = default;
bool AudioManager::isAvailable() const { return false; }
void AudioManager::setVolumes(int, int, int) {}
void AudioManager::play(Sound, double) {}
void AudioManager::playMusic(Music) {}
void AudioManager::setMusicDucked(bool) {}

#endif
