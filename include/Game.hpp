#pragma once

#include "AudioSystem.hpp"
#include "Character.hpp"
#include "RenderSystem.hpp"

#include <memory>
#include <vector>

class Game final {
public:
    Game() = default;
    ~Game();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    bool Initialize();
    void Update(float deltaTime);
    void Render();
    [[nodiscard]] bool IsFinished() const noexcept { return finished_; }

private:
    enum class Phase { Preparation, Chaos, BossFight, Victory, Defeat };

    std::unique_ptr<PlayerKasyan> player_;
    std::unique_ptr<AllyPudzhik> pudzhik_;
    std::unique_ptr<AllyTuzlim> tuzlim_;
    std::vector<std::unique_ptr<EnemyCharacter>> omon_;
    std::unique_ptr<BossBabka> babka_;
    std::unique_ptr<BossDed> ded_;
    RenderSystem renderer_;
    AudioSystem* audio_ = nullptr;
    Phase phase_ = Phase::Preparation;
    bool finished_ = false;
    bool gnomeStolen_ = false;
    bool lastFlameState_ = false;
    bool lastMinigunState_ = false;
    float elapsedTime_ = 0.0F;
    float interactionHintTimer_ = 0.0F;

    static constexpr float worldWidth_ = 1800.0F;
    static constexpr float worldHeight_ = 1300.0F;

    void StartChaos();
    void StartBossFight();
    void AttackNearestTarget();
    void UpdateAllies(float deltaTime);
    void UpdateCombat(float deltaTime);
    [[nodiscard]] Vector2 GetPlayerPosition() const noexcept;
    [[nodiscard]] float GetHeatDistortionIntensity() const noexcept;
    void DrawWorld() const;
    void DrawHud() const;
};
