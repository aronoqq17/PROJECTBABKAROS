#include "Character.hpp"
#include <algorithm>
#include <utility>

namespace babka {
Character::Character(std::string name, int maxHp)
    : name_(std::move(name)), maxHp_(std::max(1, maxHp)), hp_(maxHp_) {}
void Character::takeDamage(int amount) { hp_ = std::max(0, hp_ - std::max(0, amount)); }
void Character::heal(int amount) { hp_ = std::min(maxHp_, hp_ + std::max(0, amount)); }
Kasyan::Kasyan() : Character("Касьян", 30) {}
Tuzlim::Tuzlim() : Character("Тузлим", 22) {}
Pudzhik::Pudzhik() : Character("Пуджик", 38) {}
Lefondyay::Lefondyay() : Character("Лефондяй", 26) {}
Babka::Babka() : Character("Бабка", 45) {}
Ded::Ded() : Character("Дед", 50) {}
} // namespace babka
