#include "InputManager.h"

bool InputManager::isKeyDown(sf::Keyboard::Key key)
{
    return sf::Keyboard::isKeyPressed(key);
}
