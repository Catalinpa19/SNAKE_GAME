#pragma once

#include <QObject>

#include <array>

class QSoundEffect;

enum class Sound
{
    Up,
    Down,
    Left,
    Right,
    Eat,
    Hurt,
    Win
};

class SoundPlayer : public QObject
{
public:
    explicit SoundPlayer(QObject* parent = nullptr);

    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    void play(Sound sound);

private:
    std::array<QSoundEffect*, 7> m_effects{};
    bool m_enabled = true;
};
