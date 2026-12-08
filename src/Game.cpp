#include "Game.hpp"
#include <iostream>
#include <limits>

namespace babka {
namespace {
void line() { std::cout << "\n============================================================\n"; }
void status(const Character& c) {
    std::cout << c.name() << " [" << c.hp() << '/' << c.maxHp() << "] ";
}
}

int Game::readChoice(int low, int high) {
    int value;
    while (true) {
        std::cout << "> ";
        if (std::cin >> value && value >= low && value <= high) return value;
        std::cout << "Введите число от " << low << " до " << high << ".\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

void Game::run() {
    while (state_ != GameState::Quit) {
        switch (state_) {
        case GameState::Menu: showMenu(); break;
        case GameState::Preparation: preparation(); break;
        case GameState::Party: party(); break;
        case GameState::BossFight: bossFight(); break;
        case GameState::Ending: ending(partyWon_); break;
        case GameState::Quit: break;
        }
    }
    std::cout << "До встречи на следующей вписке — с разрешения взрослых!\n";
}

void Game::showMenu() {
    line();
    std::cout << "       ПРОЕКТ БАБКА: ДОРВАЛИСЬ\n"
              << "  Деревенская текстовая RPG про дружбу и последствия\n\n"
              << "1. Начать историю\n2. Выйти\n";
    state_ = readChoice(1, 2) == 1 ? GameState::Preparation : GameState::Quit;
}

void Game::preparation() {
    line();
    std::cout << "ГЛАВА I — ПЛАН ПОЧТИ ИДЕАЛЬНЫЙ\n"
              << "Тузлим рассылает приглашения, Пуджик составляет меню, а Касьян\n"
              << "пытается выяснить, вернётся ли Бабка до полуночи. У Лефондяя\n"
              << "находится садовый гном с загадочным лимонадным концентратом.\n"
              << "Компания берёт гнома только с разрешения хозяина — приключения\n"
              << "не стоят чужих вещей!\n\n"
              << "1. Собрать друзей и перейти к вечеринке\n";
    readChoice(1, 1);
    state_ = GameState::Party;
}

void Game::party() {
    line();
    std::cout << "ГЛАВА II — ДЕРЕВНЯ НЕ СПИТ\n"
              << "Вечеринка разрастается: трактор Деда нелепо застрял в надувном\n"
              << "бассейне, колонка играет частушки, а лимонадный фонтан\n"
              << "покрывает двор липкой пеной. Соседи и участковый пришли\n"
              << "проверить, всё ли в порядке. Время навести порядок и\n"
              << "договориться по-хорошему!\n\n"
              << "1. Помочь убрать двор и встретить семью\n";
    readChoice(1, 1);
    partyWon_ = true;
    state_ = GameState::BossFight;
}

bool Game::enemiesDefeated() const { return !babka_.alive() && !ded_.alive(); }

void Game::bossFight() {
    line();
    std::cout << "ФИНАЛ — СЕМЕЙНЫЙ ЧЕЛЛЕНДЖ\n"
              << "Бабка выходит с водяной брызгалкой, Дед — в картонной броне\n"
              << "«Джаггернаута». Это шуточная проверка командной работы!\n\n";
    while (!enemiesDefeated() && kasyan_.alive()) {
        ++turn_;
        std::cout << "\n--- Раунд " << turn_ << " ---\n";
        status(kasyan_); status(tuzlim_); status(pudzhik_); std::cout << "\n";
        status(babka_); status(ded_); std::cout << "\n\n"
            << "1. Попросить Пуджика прикрыть команду\n"
            << "2. Тузлим запускает колонку в режим караоке (сбивает настрой)\n"
            << "3. Касьян тушит конфетти-пожар и возвращает порядок\n"
            << "4. Передышка: восстановить силы\n";
        const int action = readChoice(1, 4);
        pudzhikGuards_ = false;
        switch (action) {
        case 1:
            pudzhikGuards_ = pudzhik_.alive();
            if (pudzhikGuards_) std::cout << "Пуджик заслоняет друзей подносом с пирогами!\n";
            else std::cout << "Пуджику нужна передышка — он не может прикрыть команду.\n";
            break;
        case 2:
            if (tuzlim_.alive()) {
                babka_.takeDamage(12);
                std::cout << "Тузлим включает победную частушку. Бабка сбивается с ритма!\n";
            } else std::cout << "Тузлим восстанавливается и пропускает ход.\n";
            break;
        case 3:
            kasyan_.heal(8);
            ded_.takeDamage(8);
            std::cout << "Касьян гасит пену и конфетти; Дед отвлёкся помогать убирать.\n";
            break;
        case 4:
            kasyan_.heal(6); pudzhik_.heal(5); tuzlim_.heal(4);
            std::cout << "Все переводят дух и набираются сил.\n";
            break;
        }
        if (!enemiesDefeated()) enemyTurn();
    }
    partyWon_ = kasyan_.alive();
    state_ = GameState::Ending;
}

void Game::enemyTurn() {
    // Условный мультяшный урон, без оружия и опасных инструкций.
    if (kasyan_.alive()) {
        const int damage = pudzhikGuards_ ? 2 : 6;
        kasyan_.takeDamage(damage);
        if (pudzhikGuards_ && pudzhik_.alive()) pudzhik_.takeDamage(3);
        std::cout << "Бабка устраивает водяной залп и ворчит: «А теперь убираемся!»\n";
    }
    if (kasyan_.alive() && ded_.alive()) {
        kasyan_.takeDamage(4);
        std::cout << "Дед грозно топает в картонной броне — Касьян теряет 4 сил.\n";
    }
}

void Game::ending(bool victory) {
    line();
    if (victory) {
        std::cout << "ХОРОШАЯ КОНЦОВКА\nБабка смеётся, Дед вытаскивает трактор, а компания вместе\n"
                  << "наводит порядок. Лефондяю возвращают гнома, участковому\n"
                  << "предлагают пирог. Тузлим уже планирует тихий вечер настолок.\n";
    } else {
        std::cout << "КОНЦОВКА «ПЕРЕДЫШКА»\nКасьян устал, и взрослые берут уборку на себя. Друзья\n"
                  << "извиняются и договариваются исправить всё утром.\n";
    }
    std::cout << "\n1. В меню\n2. Выйти\n";
    state_ = readChoice(1, 2) == 1 ? GameState::Menu : GameState::Quit;
}
} // namespace babka
