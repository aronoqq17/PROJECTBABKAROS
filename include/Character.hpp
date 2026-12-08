#pragma once
#include <string>

namespace babka {

class Character {
public:
    Character(std::string name, int maxHp);
    virtual ~Character() = default;

    const std::string& name() const noexcept { return name_; }
    int hp() const noexcept { return hp_; }
    int maxHp() const noexcept { return maxHp_; }
    bool alive() const noexcept { return hp_ > 0; }
    void takeDamage(int amount);
    void heal(int amount);

private:
    std::string name_;
    int maxHp_;
    int hp_;
};

class Kasyan final : public Character { public: Kasyan(); };
class Tuzlim final : public Character { public: Tuzlim(); };
class Pudzhik final : public Character { public: Pudzhik(); };
class Lefondyay final : public Character { public: Lefondyay(); };
class Babka final : public Character { public: Babka(); };
class Ded final : public Character { public: Ded(); };

} // namespace babka
