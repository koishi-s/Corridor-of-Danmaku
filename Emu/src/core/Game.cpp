#include "Game.h"

#include "Constants.h"
#include "GameMetrics.h"
#include "GameSettings.h"
#include "SaveData.h"
#include "SoundManager.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>

Game::Game()
    : window(sf::VideoMode({ Constants::WindowWidth, Constants::WindowHeight }), "Emu STG")
    , gameView(sf::FloatRect(
          { 0.0f, 0.0f },
          { static_cast<float>(Constants::WindowWidth),
            static_cast<float>(Constants::WindowHeight) }))
    , stateStack()
    , lastStateId(StateID::Menu)
    , fullscreen(false)
    , hasTitleMusic(false)
    , hasStageMusic(false)
    , hasBossMusic(false)
    , hasEndingMusic(false)
    , hasGameOverMusic(false)
{
    window.setFramerateLimit(Constants::TargetFPS);
    window.setKeyRepeatEnabled(false);
    updateView();
    SaveData::load();
    stateStack.switchTo(StateID::LoadingMenu);
    loadTitleMusic();
    loadStageMusic();
    loadBossMusic();
    loadEndingMusic();
    loadGameOverMusic();
    syncMusic();
    syncWindowTitle();
}

void Game::run()
{
    constexpr unsigned int MaxFixedUpdatesPerFrame = 4;

    sf::Clock clock;
    float accumulator = 0.0f;
    float fpsSampleTime = 0.0f;
    unsigned int fpsFrameCount = 0;

    while (window.isOpen())
    {
        const float frameTime = std::min(clock.restart().asSeconds(), 0.25f);
        accumulator += frameTime;
        fpsSampleTime += frameTime;
        ++fpsFrameCount;

        if (fpsSampleTime >= 0.5f)
        {
            GameMetrics::FramesPerSecond = static_cast<float>(fpsFrameCount) / fpsSampleTime;
            fpsSampleTime = 0.0f;
            fpsFrameCount = 0;
        }

        processEvents();

        unsigned int fixedUpdateCount = 0;
        while (accumulator >= Constants::FixedDeltaTime
               && fixedUpdateCount < MaxFixedUpdatesPerFrame)
        {
            update(Constants::FixedDeltaTime);
            accumulator -= Constants::FixedDeltaTime;
            ++fixedUpdateCount;
        }

        if (fixedUpdateCount >= MaxFixedUpdatesPerFrame)
        {
            accumulator = 0.0f;
        }

        render();
    }
}

void Game::processEvents()
{
    while (const std::optional event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window.close();
            continue;
        }

        if (const auto* key = event->getIf<sf::Event::KeyPressed>();
            key != nullptr
            && key->code == sf::Keyboard::Key::Enter
            && key->alt)
        {
            toggleFullscreen();
            continue;
        }

        if (event->is<sf::Event::Resized>())
        {
            updateView();
        }

        stateStack.handleEvent(*event);

        if (stateStack.shouldExit())
        {
            window.close();
            return;
        }
    }
}

void Game::update(float dt)
{
    SaveData::addPlayTime(dt);
    stateStack.update(dt);
    SoundManager::update(dt);

    if (stateStack.shouldExit())
    {
        window.close();
        return;
    }

    syncMusic();
    syncWindowTitle();
}

void Game::render()
{
    window.clear();
    stateStack.render(window);
    window.display();
}

void Game::toggleFullscreen()
{
    fullscreen = !fullscreen;

    if (fullscreen)
    {
        window.create(
            sf::VideoMode::getDesktopMode(),
            "Emu STG",
            sf::Style::Default,
            sf::State::Fullscreen);
    }
    else
    {
        window.create(
            sf::VideoMode({ Constants::WindowWidth, Constants::WindowHeight }),
            "Emu STG",
            sf::Style::Default,
            sf::State::Windowed);
    }

    window.setFramerateLimit(Constants::TargetFPS);
    window.setKeyRepeatEnabled(false);
    updateView();

    lastStateId = StateID::Exit;
    syncWindowTitle();
}

void Game::updateView()
{
    const sf::Vector2u windowSize = window.getSize();
    if (windowSize.x == 0 || windowSize.y == 0)
    {
        return;
    }

    const float windowRatio = static_cast<float>(windowSize.x)
                            / static_cast<float>(windowSize.y);
    const float gameRatio = static_cast<float>(Constants::WindowWidth)
                          / static_cast<float>(Constants::WindowHeight);
    sf::FloatRect viewport({ 0.0f, 0.0f }, { 1.0f, 1.0f });

    if (windowRatio > gameRatio)
    {
        viewport.size.x = gameRatio / windowRatio;
        viewport.position.x = (1.0f - viewport.size.x) * 0.5f;
    }
    else if (windowRatio < gameRatio)
    {
        viewport.size.y = windowRatio / gameRatio;
        viewport.position.y = (1.0f - viewport.size.y) * 0.5f;
    }

    gameView.setViewport(viewport);
    window.setView(gameView);
}

void Game::syncWindowTitle()
{
    const StateID current = stateStack.currentStateId();

    if (current == lastStateId)
    {
        return;
    }

    lastStateId = current;

    switch (current)
    {
    case StateID::LoadingMenu:
    case StateID::LoadingPlay:
    case StateID::LoadingPractice:
        window.setTitle("Emu STG - Loading");
        break;
    case StateID::Menu:
        window.setTitle("Emu STG - Menu");
        break;
    case StateID::PlayData:
        window.setTitle("Emu STG - Play Data");
        break;
    case StateID::Manual:
        window.setTitle("Emu STG - Manual");
        break;
    case StateID::MusicRoom:
        window.setTitle("Emu STG - Music Room");
        break;
    case StateID::Option:
        window.setTitle("Emu STG - Option");
        break;
    case StateID::Play:
        window.setTitle("Emu STG - Playing");
        break;
    case StateID::Practice:
        window.setTitle("Emu STG - Practice");
        break;
    case StateID::Pause:
        window.setTitle("Emu STG - Pause");
        break;
    case StateID::GameOver:
        window.setTitle("Emu STG - Game Over");
        break;
    case StateID::Ending:
        window.setTitle("Emu STG - Ending");
        break;
    case StateID::Exit:
        break;
    }
}

void Game::loadTitleMusic()
{
    const std::array<std::filesystem::path, 3> candidates = {
        "assets/bgm/title.ogg",
        "Emu/assets/bgm/title.ogg",
        "../../Emu/assets/bgm/title.ogg"
    };

    for (const auto& path : candidates)
    {
        if (titleMusic.openFromFile(path))
        {
            hasTitleMusic = true;
            titleMusic.setLooping(true);
            titleMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));
            return;
        }
    }

    std::cerr << "Failed to load title music: assets/bgm/title.ogg\n";
}

void Game::loadStageMusic()
{
    const std::array<std::filesystem::path, 3> candidates = {
        "assets/bgm/stage.ogg",
        "Emu/assets/bgm/stage.ogg",
        "../../Emu/assets/bgm/stage.ogg"
    };

    for (const auto& path : candidates)
    {
        if (stageMusic.openFromFile(path))
        {
            hasStageMusic = true;
            stageMusic.setLooping(true);
            stageMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));
            return;
        }
    }

    std::cerr << "Failed to load stage music: assets/bgm/stage.ogg\n";
}

void Game::loadBossMusic()
{
    const std::array<std::filesystem::path, 3> candidates = {
        "assets/bgm/boss.ogg",
        "Emu/assets/bgm/boss.ogg",
        "../../Emu/assets/bgm/boss.ogg"
    };

    for (const auto& path : candidates)
    {
        if (bossMusic.openFromFile(path))
        {
            hasBossMusic = true;
            bossMusic.setLooping(true);
            bossMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));
            return;
        }
    }

    std::cerr << "Failed to load boss music: assets/bgm/boss.ogg\n";
}

void Game::loadEndingMusic()
{
    const std::array<std::filesystem::path, 3> candidates = {
        "assets/bgm/ending.ogg",
        "Emu/assets/bgm/ending.ogg",
        "../../Emu/assets/bgm/ending.ogg"
    };

    for (const auto& path : candidates)
    {
        if (endingMusic.openFromFile(path))
        {
            hasEndingMusic = true;
            endingMusic.setLooping(true);
            endingMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));
            return;
        }
    }

    std::cerr << "Failed to load ending music: assets/bgm/ending.ogg\n";
}

void Game::loadGameOverMusic()
{
    const std::array<std::filesystem::path, 3> candidates = {
        "assets/bgm/gameover.ogg",
        "Emu/assets/bgm/gameover.ogg",
        "../../Emu/assets/bgm/gameover.ogg"
    };

    for (const auto& path : candidates)
    {
        if (gameOverMusic.openFromFile(path))
        {
            hasGameOverMusic = true;
            gameOverMusic.setLooping(true);
            gameOverMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));
            return;
        }
    }

    std::cerr << "Failed to load game over music: assets/bgm/gameover.ogg\n";
}

void Game::syncMusic()
{
    const StateID current = stateStack.currentStateId();
    const bool isTitleArea = current == StateID::Menu
                          || current == StateID::PlayData
                          || current == StateID::Manual
                          || current == StateID::MusicRoom
                          || current == StateID::Option;
    const bool shouldPlayTitle = isTitleArea
                              && !(current == StateID::MusicRoom
                                   && GameSettings::MusicRoomTrackActive);
    const bool inPlayState = current == StateID::Play || current == StateID::Pause;
    const bool shouldPlayBoss = inPlayState && GameSettings::BossMusicActive;
    const bool shouldPlayStage = inPlayState && !GameSettings::BossMusicActive;

    if (hasTitleMusic)
    {
        titleMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));

        if (shouldPlayTitle && titleMusic.getStatus() != sf::SoundSource::Status::Playing)
        {
            titleMusic.play();
        }
        else if (!shouldPlayTitle && titleMusic.getStatus() != sf::SoundSource::Status::Stopped)
        {
            titleMusic.stop();
        }
    }

    if (hasStageMusic)
    {
        stageMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));

        if (shouldPlayStage && stageMusic.getStatus() != sf::SoundSource::Status::Playing)
        {
            stageMusic.play();
        }
        else if (!shouldPlayStage && stageMusic.getStatus() != sf::SoundSource::Status::Stopped)
        {
            stageMusic.stop();
        }
    }

    if (hasBossMusic)
    {
        bossMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));

        if (shouldPlayBoss && bossMusic.getStatus() != sf::SoundSource::Status::Playing)
        {
            bossMusic.play();
        }
        else if (!shouldPlayBoss && bossMusic.getStatus() != sf::SoundSource::Status::Stopped)
        {
            bossMusic.stop();
        }
    }

    if (hasEndingMusic)
    {
        endingMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));

        if (current == StateID::Ending
            && endingMusic.getStatus() != sf::SoundSource::Status::Playing)
        {
            endingMusic.play();
        }
        else if (current != StateID::Ending
                 && endingMusic.getStatus() != sf::SoundSource::Status::Stopped)
        {
            endingMusic.stop();
        }
    }

    if (hasGameOverMusic)
    {
        gameOverMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));

        if (current == StateID::GameOver
            && gameOverMusic.getStatus() != sf::SoundSource::Status::Playing)
        {
            gameOverMusic.play();
        }
        else if (current != StateID::GameOver
                 && gameOverMusic.getStatus() != sf::SoundSource::Status::Stopped)
        {
            gameOverMusic.stop();
        }
    }
}
