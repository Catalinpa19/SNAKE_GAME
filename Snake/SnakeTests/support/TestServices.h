#pragma once

#include "Factory.h"

#include <QTemporaryDir>

#include <string>

// The real services of SnakeLogic on a new profile in a temporary folder, so every test starts from
// zero and the player's profile is never touched.
class TestServices
{
public:
    TestServices()
        : services(load())
    {
    }

    // A second set of services reading the same file, as after restarting the game.
    SnakeLogic::Services load() const
    {
        return SnakeLogic::Factory::createServices((m_folder.path() + "/profile.json").toLocal8Bit().toStdString());
    }

    void eatDrumsticks(int count)
    {
        for (int i = 0; i < count; ++i)
            services.progress->onAppleEaten();
    }

private:
    QTemporaryDir m_folder;

public:
    SnakeLogic::Services services;
};
