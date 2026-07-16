#pragma once

#include <SFML/Audio/Music.hpp>
#include <SFML/Graphics.hpp>

#include "StateStack.h"

class Game
{
public:
    Game();

    void run();

private:
    void processEvents();
    void update(float dt);
    void render();
    void toggleFullscreen();
    void updateView();
    void syncWindowTitle();
    void loadTitleMusic();
    void loadStageMusic();
    void loadBossMusic();
    void loadEndingMusic();
    void loadGameOverMusic();
    void syncMusic();

    sf::RenderWindow window;
    sf::View gameView;
    StateStack stateStack;
    StateID lastStateId;
    bool fullscreen;

    sf::Music titleMusic;
    bool hasTitleMusic;
    sf::Music stageMusic;
    bool hasStageMusic;
    sf::Music bossMusic;
    bool hasBossMusic;
    sf::Music endingMusic;
    bool hasEndingMusic;
    sf::Music gameOverMusic;
    bool hasGameOverMusic;
};
