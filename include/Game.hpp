#pragma once
#include "Character.hpp"
#include <string>

namespace babka {

enum class GameState { Menu, Preparation, Party, BossFight, Ending, Quit };

class Game {
public:
    void run();
private:
    GameState state_ = GameState::Menu;
    Kasyan kasyan_;
    Tuzlim tuzlim_;
    Pudzhik pudzhik_;
    Lefondyay lefondyay_;
    Babka babka_;
    Ded ded_;
    int turn_ = 0;
    bool pudzhikGuards_ = false;
    bool partyWon_ = false;

    void showMenu();
    void preparation();
    void party();
    void bossFight();
    void ending(bool victory);
    int readChoice(int low, int high);
    void enemyTurn();
    bool enemiesDefeated() const;
};

} // namespace babka
