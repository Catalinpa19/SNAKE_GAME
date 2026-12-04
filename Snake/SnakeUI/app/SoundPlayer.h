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

// Eat, Hurt and Win follow what QtGameObserver reports; the four direction sounds follow the keys in GameScreen.
class SoundPlayer : public QObject
{
public:
    explicit SoundPlayer(QObject* parent = nullptr);

    void setEnabled(bool enabled);
    void play(Sound sound);

private:
    std::array<QSoundEffect*, 7> m_effects{};
    bool m_enabled = true;
};
