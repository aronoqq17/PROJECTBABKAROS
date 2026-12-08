#pragma once

#include <raylib.h>

#include <string>

class RenderSystem;

// World-space units are metres; the ground is the X/Z plane and Y is height.
class Character {
public:
    Character(std::string name, Vector3 position, float maxHp, float panicLevel = 0.0F);
    virtual ~Character() = default;
    Character(const Character&) = delete;
    Character& operator=(const Character&) = delete;

    virtual void Update(float deltaTime, Vector3 targetPosition) = 0;
    virtual void Draw(RenderSystem& renderer, float timeSeconds) const;
    virtual void TakeDamage(float amount);

    [[nodiscard]] bool IsAlive() const noexcept { return hp_ > 0.0F; }
    [[nodiscard]] Vector3 GetPosition() const noexcept { return position_; }
    [[nodiscard]] Vector3 GetVelocity() const noexcept { return velocity_; }
    [[nodiscard]] float GetHp() const noexcept { return hp_; }
    [[nodiscard]] float GetMaxHp() const noexcept { return maxHp_; }
    [[nodiscard]] float GetPanicLevel() const noexcept { return panicLevel_; }
    [[nodiscard]] const std::string& GetName() const noexcept { return name_; }
    [[nodiscard]] float DistanceTo(Vector3 point) const noexcept;
    void SetPosition(Vector3 point) noexcept { position_ = point; }
    void SetPanicLevel(float value) noexcept;

protected:
    std::string name_;
    Vector3 position_{};
    Vector3 velocity_{};
    float hp_ = 1.0F;
    float maxHp_ = 1.0F;
    float panicLevel_ = 0.0F;
    float yaw_ = 0.0F;

    void DrawHealthBar3D(RenderSystem& renderer, Color color, float height = 2.7F) const;
};

class PlayerKasyan final : public Character {
public:
    explicit PlayerKasyan(Vector3 position);
    void Update(float deltaTime, Vector3 targetPosition) override;
    void Draw(RenderSystem& renderer, float timeSeconds) const override;
    void TakeDamage(float amount) override;
    void SetMoveInput(Vector2 input) noexcept { moveInput_ = input; }
    void SetSprinting(bool value) noexcept { sprinting_ = value; }
    void ApplyBurning(float durationSeconds) noexcept;
    [[nodiscard]] bool IsBurning() const noexcept { return burnTimer_ > 0.0F; }
    [[nodiscard]] float GetAttackDamage() const noexcept;
    [[nodiscard]] float GetAttackRange() const noexcept { return 2.45F; }
    [[nodiscard]] bool IsAttackReady() const noexcept { return attackCooldown_ <= 0.0F; }
    void StartAttack() noexcept { attackCooldown_ = 0.42F; }
    [[nodiscard]] float GetSpeed() const noexcept { return sprinting_ ? 5.8F : 4.05F; }
private:
    Vector2 moveInput_{};
    bool sprinting_ = false;
    float attackCooldown_ = 0.0F;
    float burnTimer_ = 0.0F;
    float burnDamageTimer_ = 0.0F;
};

class AllyPudzhik final : public Character {
public:
    explicit AllyPudzhik(Vector3 position);
    void Update(float deltaTime, Vector3 targetPosition) override;
    void Draw(RenderSystem& renderer, float timeSeconds) const override;
    void TakeDamage(float amount) override;
    [[nodiscard]] float GetAttackDamage() const noexcept { return 29.0F; }
    [[nodiscard]] float GetAttackRange() const noexcept { return 1.9F; }
    [[nodiscard]] bool IsAttackReady() const noexcept { return attackCooldown_ <= 0.0F; }
    void StartAttack() noexcept { attackCooldown_ = 1.15F; }
private:
    float attackCooldown_ = 0.0F;
};

class AllyTuzlim final : public Character {
public:
    explicit AllyTuzlim(Vector3 position);
    void Update(float deltaTime, Vector3 targetPosition) override;
    void Draw(RenderSystem& renderer, float timeSeconds) const override;
    [[nodiscard]] float GetAuraRadius() const noexcept { return 5.2F; }
    [[nodiscard]] float GetAttackDamage() const noexcept { return 14.0F; }
    [[nodiscard]] float GetAttackRange() const noexcept { return 6.0F; }
    [[nodiscard]] bool IsAttackReady() const noexcept { return attackCooldown_ <= 0.0F; }
    void StartAttack() noexcept { attackCooldown_ = 0.82F; }
private:
    float attackCooldown_ = 0.0F;
};

class BossBabka final : public Character {
public:
    explicit BossBabka(Vector3 position);
    void Update(float deltaTime, Vector3 targetPosition) override;
    void Draw(RenderSystem& renderer, float timeSeconds) const override;
    [[nodiscard]] bool IsFlameActive() const noexcept { return flameTimer_ > 0.0F; }
    [[nodiscard]] float GetAttackRadius() const noexcept { return 6.4F; }
    [[nodiscard]] float GetDamagePerSecond() const noexcept { return 21.0F; }
private:
    float attackTimer_ = 2.0F;
    float flameTimer_ = 0.0F;
};

class BossDed final : public Character {
public:
    explicit BossDed(Vector3 position);
    void Update(float deltaTime, Vector3 targetPosition) override;
    void Draw(RenderSystem& renderer, float timeSeconds) const override;
    [[nodiscard]] bool IsFiring() const noexcept { return firingTimer_ > 0.0F; }
    [[nodiscard]] float GetSpinUp() const noexcept { return spinUp_; }
    [[nodiscard]] float GetAttackRadius() const noexcept { return 8.2F; }
    [[nodiscard]] float GetDamagePerSecond() const noexcept { return 31.0F; }
private:
    float spinUp_ = 0.0F;
    float firingTimer_ = 0.0F;
};

class EnemyCharacter final : public Character {
public:
    EnemyCharacter(std::string name, Vector3 position);
    void Update(float deltaTime, Vector3 targetPosition) override;
    void Draw(RenderSystem& renderer, float timeSeconds) const override;
    [[nodiscard]] bool CanAttack() const noexcept { return attackCooldown_ <= 0.0F; }
    void StartAttack() noexcept { attackCooldown_ = 1.0F; }
    [[nodiscard]] float GetAttackDamage() const noexcept { return 7.5F; }
    [[nodiscard]] float GetAttackRange() const noexcept { return 1.65F; }
private:
    float attackCooldown_ = 0.0F;
};
