#pragma once

#include <raylib.h>

#include <string>

// All actors use world-space pixel coordinates. The game owns characters with
// std::unique_ptr; this base class intentionally has a virtual destructor.
class Character {
public:
    Character(std::string name, Vector2 position, float maxHp, float panicLevel = 0.0F);
    virtual ~Character() = default;

    Character(const Character&) = delete;
    Character& operator=(const Character&) = delete;
    Character(Character&&) = default;
    Character& operator=(Character&&) = default;

    virtual void Update(float deltaTime, Vector2 targetPosition) = 0;
    virtual void Draw() const;
    virtual void TakeDamage(float amount);

    [[nodiscard]] bool IsAlive() const noexcept { return hp_ > 0.0F; }
    [[nodiscard]] Vector2 GetPosition() const noexcept { return position_; }
    [[nodiscard]] Vector2 GetVelocity() const noexcept { return velocity_; }
    [[nodiscard]] float GetHp() const noexcept { return hp_; }
    [[nodiscard]] float GetMaxHp() const noexcept { return maxHp_; }
    [[nodiscard]] float GetPanicLevel() const noexcept { return panicLevel_; }
    [[nodiscard]] const std::string& GetName() const noexcept { return name_; }
    [[nodiscard]] float DistanceTo(Vector2 point) const noexcept;

    void SetPosition(Vector2 position) noexcept { position_ = position; }
    void SetPanicLevel(float value) noexcept;

protected:
    std::string name_;
    Vector2 position_{};
    Vector2 velocity_{};
    float hp_ = 1.0F;
    float maxHp_ = 1.0F;
    float panicLevel_ = 0.0F;
    float radius_ = 18.0F;

    void DrawHealthBar(Color color) const;
};

class PlayerKasyan final : public Character {
public:
    explicit PlayerKasyan(Vector2 position);
    void Update(float deltaTime, Vector2 targetPosition) override;
    void Draw() const override;
    void TakeDamage(float amount) override;

    void SetMoveInput(Vector2 input) noexcept { moveInput_ = input; }
    void SetSprinting(bool sprinting) noexcept { sprinting_ = sprinting; }
    void ApplyBurning(float durationSeconds) noexcept;
    [[nodiscard]] bool IsBurning() const noexcept { return burnTimer_ > 0.0F; }
    [[nodiscard]] float GetAttackDamage() const noexcept;
    [[nodiscard]] float GetAttackRange() const noexcept { return 92.0F; }
    [[nodiscard]] bool IsAttackReady() const noexcept { return attackCooldown_ <= 0.0F; }
    void StartAttack() noexcept { attackCooldown_ = 0.38F; }
    [[nodiscard]] float GetSpeed() const noexcept { return sprinting_ ? 235.0F : 170.0F; }

private:
    Vector2 moveInput_{};
    bool sprinting_ = false;
    float attackCooldown_ = 0.0F;
    float burnTimer_ = 0.0F;
    float burnDamageTimer_ = 0.0F;
};

class AllyPudzhik final : public Character {
public:
    explicit AllyPudzhik(Vector2 position);
    void Update(float deltaTime, Vector2 targetPosition) override;
    void Draw() const override;
    void TakeDamage(float amount) override;
    [[nodiscard]] float GetAttackDamage() const noexcept { return 26.0F; }
    [[nodiscard]] float GetAttackRange() const noexcept { return 64.0F; }
    [[nodiscard]] bool IsAttackReady() const noexcept { return attackCooldown_ <= 0.0F; }
    void StartAttack() noexcept { attackCooldown_ = 1.1F; }

private:
    float attackCooldown_ = 0.0F;
};

class AllyTuzlim final : public Character {
public:
    explicit AllyTuzlim(Vector2 position);
    void Update(float deltaTime, Vector2 targetPosition) override;
    void Draw() const override;
    [[nodiscard]] float GetAuraRadius() const noexcept { return 190.0F; }
    [[nodiscard]] float GetAttackDamage() const noexcept { return 12.0F; }
    [[nodiscard]] float GetAttackRange() const noexcept { return 220.0F; }
    [[nodiscard]] bool IsAttackReady() const noexcept { return attackCooldown_ <= 0.0F; }
    void StartAttack() noexcept { attackCooldown_ = 0.8F; }

private:
    float attackCooldown_ = 0.0F;
};

class BossBabka final : public Character {
public:
    explicit BossBabka(Vector2 position);
    void Update(float deltaTime, Vector2 targetPosition) override;
    void Draw() const override;
    [[nodiscard]] bool IsFlameActive() const noexcept { return flameTimer_ > 0.0F; }
    [[nodiscard]] float GetAttackRadius() const noexcept { return 245.0F; }
    [[nodiscard]] float GetDamagePerSecond() const noexcept { return 24.0F; }

private:
    float attackTimer_ = 2.0F;
    float flameTimer_ = 0.0F;
};

class BossDed final : public Character {
public:
    explicit BossDed(Vector2 position);
    void Update(float deltaTime, Vector2 targetPosition) override;
    void Draw() const override;
    [[nodiscard]] bool IsFiring() const noexcept { return firingTimer_ > 0.0F; }
    [[nodiscard]] float GetSpinUp() const noexcept { return spinUp_; }
    [[nodiscard]] float GetAttackRadius() const noexcept { return 325.0F; }
    [[nodiscard]] float GetDamagePerSecond() const noexcept { return 34.0F; }

private:
    float spinUp_ = 0.0F;
    float firingTimer_ = 0.0F;
};

// Basic enemy used for the OMON wave. It actively closes distance and attacks
// on contact; it is deliberately separate from the named boss behavior.
class EnemyCharacter final : public Character {
public:
    EnemyCharacter(std::string name, Vector2 position);
    void Update(float deltaTime, Vector2 targetPosition) override;
    void Draw() const override;
    [[nodiscard]] bool CanAttack() const noexcept { return attackCooldown_ <= 0.0F; }
    void StartAttack() noexcept { attackCooldown_ = 1.0F; }
    [[nodiscard]] float GetAttackDamage() const noexcept { return 8.0F; }
    [[nodiscard]] float GetAttackRange() const noexcept { return 42.0F; }

private:
    float attackCooldown_ = 0.0F;
};
