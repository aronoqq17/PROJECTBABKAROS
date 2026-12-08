#include "Game.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

#ifndef BABKAROS_ASSET_DIR
#define BABKAROS_ASSET_DIR "assets"
#endif

Game::~Game() {
    // Release OpenGL/audio resources before the window/context is destroyed.
    renderer_.Shutdown();
    if (audio_ != nullptr) audio_->Shutdown();
}

namespace {
float Distance(Vector2 a, Vector2 b) noexcept {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

Vector2 Add(Vector2 a, Vector2 b) noexcept {
    return Vector2{a.x + b.x, a.y + b.y};
}

const char* PhaseName(int phase) noexcept {
    switch (phase) {
        case 0: return "PREPARATION: steal Lefondyai's garden gnome (E)";
        case 1: return "CHAOS: keep the house standing; clear the OMON wave";
        case 2: return "FINAL FIGHT: Babka and Ded are back";
        case 3: return "VICTORY! The village will never be the same.";
        default: return "GAME OVER - press ESC to quit";
    }
}
} // namespace

bool Game::Initialize() {
    player_ = std::make_unique<PlayerKasyan>(Vector2{520.0F, 475.0F});
    pudzhik_ = std::make_unique<AllyPudzhik>(Vector2{480.0F, 520.0F});
    tuzlim_ = std::make_unique<AllyTuzlim>(Vector2{555.0F, 525.0F});

    if (!renderer_.Initialize(GetScreenWidth(), GetScreenHeight(), BABKAROS_ASSET_DIR "/shaders/heat_distortion.frag")) {
        TraceLog(LOG_ERROR, "Could not initialize the off-screen render target.");
        return false;
    }
    audio_ = &AudioSystem::GetInstance();
    if (audio_->Initialize(BABKAROS_ASSET_DIR)) audio_->PlayMusic("village_bass", 0.38F);
    renderer_.Follow(player_->GetPosition());
    return true;
}

Vector2 Game::GetPlayerPosition() const noexcept {
    return player_ ? player_->GetPosition() : Vector2{0.0F, 0.0F};
}

void Game::StartChaos() {
    phase_ = Phase::Chaos;
    audio_->PlaySound("pickup", 0.9F);
    audio_->PlaySound("omen", 0.75F);
    const Vector2 p = GetPlayerPosition();
    constexpr std::array<Vector2, 6> offsets{{
        Vector2{-250.0F, -95.0F}, Vector2{-165.0F, 170.0F}, Vector2{80.0F, -250.0F},
        Vector2{260.0F, 90.0F}, Vector2{190.0F, 270.0F}, Vector2{-325.0F, 35.0F}
    }};
    omon_.clear();
    for (std::size_t i = 0; i < offsets.size(); ++i) {
        const Vector2 pos = Add(p, offsets[i]);
        omon_.push_back(std::make_unique<EnemyCharacter>("OMON", pos));
    }
}

void Game::StartBossFight() {
    phase_ = Phase::BossFight;
    const Vector2 p = GetPlayerPosition();
    babka_ = std::make_unique<BossBabka>(Vector2{p.x + 290.0F, p.y - 145.0F});
    ded_ = std::make_unique<BossDed>(Vector2{p.x + 370.0F, p.y + 135.0F});
    audio_->PlaySound("omen", 1.0F);
}

void Game::AttackNearestTarget() {
    if (!player_->IsAttackReady()) return;
    Character* closest = nullptr;
    float closestDistance = player_->GetAttackRange();
    const Vector2 origin = player_->GetPosition();
    const auto consider = [&closest, &closestDistance, origin](Character* candidate) {
        if (candidate == nullptr || !candidate->IsAlive()) return;
        const float distance = Distance(origin, candidate->GetPosition());
        if (distance < closestDistance) {
            closestDistance = distance;
            closest = candidate;
        }
    };
    for (auto& enemy : omon_) consider(enemy.get());
    if (babka_) consider(babka_.get());
    if (ded_) consider(ded_.get());
    if (closest != nullptr) {
        closest->TakeDamage(player_->GetAttackDamage());
        player_->StartAttack();
        audio_->PlaySound("hit", 0.65F);
    }
}

void Game::UpdateAllies(float deltaTime) {
    const Vector2 playerPosition = GetPlayerPosition();
    pudzhik_->Update(deltaTime, playerPosition);
    tuzlim_->Update(deltaTime, playerPosition);

    const auto getTargets = [this]() {
        std::vector<Character*> targets;
        targets.reserve(omon_.size() + 2U);
        for (auto& enemy : omon_) targets.push_back(enemy.get());
        if (babka_) targets.push_back(babka_.get());
        if (ded_) targets.push_back(ded_.get());
        return targets;
    };
    const std::vector<Character*> targets = getTargets();

    const auto allyAttack = [&targets, this](Character& ally, float range, float damage, bool ready, auto startAttack) {
        if (!ready) return;
        Character* target = nullptr;
        float bestDistance = range;
        for (Character* candidate : targets) {
            if (candidate == nullptr || !candidate->IsAlive()) continue;
            const float distance = Distance(ally.GetPosition(), candidate->GetPosition());
            if (distance < bestDistance) {
                bestDistance = distance;
                target = candidate;
            }
        }
        if (target != nullptr) {
            target->TakeDamage(damage);
            startAttack();
            (void)this;
        }
    };
    allyAttack(*pudzhik_, pudzhik_->GetAttackRange(), pudzhik_->GetAttackDamage(),
               pudzhik_->IsAttackReady(), [this]() { pudzhik_->StartAttack(); });
    allyAttack(*tuzlim_, tuzlim_->GetAttackRange(), tuzlim_->GetAttackDamage(),
               tuzlim_->IsAttackReady(), [this]() { tuzlim_->StartAttack(); });

    // Tuzlim's hype aura steadies Kasyan's nerves and makes the panic meter recover faster.
    if (Distance(tuzlim_->GetPosition(), playerPosition) <= tuzlim_->GetAuraRadius()) {
        player_->SetPanicLevel(player_->GetPanicLevel() - 2.0F * deltaTime);
    }
}

void Game::UpdateCombat(float deltaTime) {
    const Vector2 playerPosition = GetPlayerPosition();
    if (phase_ == Phase::Chaos) {
        for (auto& enemy : omon_) {
            enemy->Update(deltaTime, playerPosition);
            if (enemy->CanAttack() && enemy->DistanceTo(playerPosition) <= enemy->GetAttackRange()) {
                player_->TakeDamage(enemy->GetAttackDamage());
                enemy->StartAttack();
            }
        }
        std::erase_if(omon_, [](const std::unique_ptr<EnemyCharacter>& enemy) { return !enemy->IsAlive(); });
        if (omon_.empty()) StartBossFight();
    }

    if (phase_ == Phase::BossFight && babka_ && ded_) {
        babka_->Update(deltaTime, playerPosition);
        ded_->Update(deltaTime, playerPosition);

        const bool flameActive = babka_->IsFlameActive();
        if (flameActive && babka_->DistanceTo(playerPosition) <= babka_->GetAttackRadius()) {
            player_->TakeDamage(babka_->GetDamagePerSecond() * deltaTime);
            player_->ApplyBurning(2.0F);
        }
        const bool minigunActive = ded_->IsFiring();
        if (minigunActive && ded_->DistanceTo(playerPosition) <= ded_->GetAttackRadius()) {
            player_->TakeDamage(ded_->GetDamagePerSecond() * deltaTime);
        }
        if (flameActive && !lastFlameState_) audio_->playSpatialSound("flamethrower", babka_->GetPosition(), playerPosition);
        if (minigunActive && !lastMinigunState_) audio_->playSpatialSound("minigun", ded_->GetPosition(), playerPosition);
        lastFlameState_ = flameActive;
        lastMinigunState_ = minigunActive;

        if (!babka_->IsAlive() && !ded_->IsAlive()) phase_ = Phase::Victory;
    }

    if (!player_->IsAlive()) phase_ = Phase::Defeat;
}

void Game::Update(float deltaTime) {
    if (finished_) return;
    deltaTime = std::clamp(deltaTime, 0.0F, 0.05F);
    elapsedTime_ += deltaTime;
    interactionHintTimer_ = std::max(0.0F, interactionHintTimer_ - deltaTime);
    audio_->Update();

    if (IsKeyPressed(KEY_ESCAPE)) {
        finished_ = true;
        return;
    }
    if (phase_ == Phase::Victory || phase_ == Phase::Defeat) {
        if (IsKeyPressed(KEY_ENTER)) finished_ = true;
        return;
    }

    Vector2 movement{0.0F, 0.0F};
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) movement.x -= 1.0F;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) movement.x += 1.0F;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) movement.y -= 1.0F;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) movement.y += 1.0F;
    player_->SetMoveInput(movement);
    player_->SetSprinting(IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT));
    player_->Update(deltaTime, GetPlayerPosition());

    Vector2 playerPosition = GetPlayerPosition();
    playerPosition.x = std::clamp(playerPosition.x, 45.0F, worldWidth_ - 45.0F);
    playerPosition.y = std::clamp(playerPosition.y, 45.0F, worldHeight_ - 45.0F);
    player_->SetPosition(playerPosition);
    renderer_.Follow(playerPosition);

    if (phase_ == Phase::Preparation && IsKeyPressed(KEY_E)) {
        if (Distance(playerPosition, Vector2{395.0F, 365.0F}) <= 95.0F) {
            gnomeStolen_ = true;
            StartChaos();
        } else {
            interactionHintTimer_ = 1.4F;
        }
    }

    if (IsKeyPressed(KEY_F) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) AttackNearestTarget();
    UpdateAllies(deltaTime);
    UpdateCombat(deltaTime);

    if (phase_ == Phase::Victory || phase_ == Phase::Defeat) return;
}

float Game::GetHeatDistortionIntensity() const noexcept {
    if (phase_ == Phase::BossFight && babka_ && babka_->IsFlameActive()) return 0.92F;
    return 0.0F;
}

void Game::DrawWorld() const {
    // A deliberately lightweight, tile-based isometric-inspired village floor.
    for (int y = 0; y <= static_cast<int>(worldHeight_); y += 72) {
        for (int x = 0; x <= static_cast<int>(worldWidth_); x += 96) {
            const bool alternate = ((x / 96) + (y / 72)) % 2 == 0;
            DrawPoly(Vector2{static_cast<float>(x), static_cast<float>(y)}, 4, 53.0F, 45.0F,
                     alternate ? Color{57, 92, 68, 255} : Color{64, 101, 73, 255});
        }
    }
    // Village boundary and a few playful, readable landmarks.
    DrawRectangleLines(0, 0, static_cast<int>(worldWidth_), static_cast<int>(worldHeight_), Color{183, 161, 105, 255});
    DrawRectangle(180, 205, 275, 185, Color{116, 67, 48, 255});
    DrawTriangle(Vector2{155.0F, 212.0F}, Vector2{482.0F, 212.0F}, Vector2{320.0F, 115.0F}, Color{93, 40, 38, 255});
    DrawRectangle(260, 284, 48, 106, Color{52, 38, 32, 255});
    DrawRectangle(1120, 365, 310, 205, Color{44, 111, 159, 255});
    DrawRectangleLines(1120, 365, 310, 205, Color{207, 218, 211, 255});
    DrawText("POOL", 1230, 444, 24, WHITE);
    DrawRectangle(1280, 570, 145, 68, Color{143, 49, 41, 255});
    DrawCircle(1305, 640, 24.0F, DARKGRAY);
    DrawCircle(1395, 640, 24.0F, DARKGRAY);
    DrawText("ZAPOROZHETS", 1284, 590, 15, RAYWHITE);

    // Crowd-scale chaos is suggested with a large, deterministic crowd field
    // rather than thousands of individual physics actors.
    if (phase_ == Phase::Chaos || phase_ == Phase::BossFight || phase_ == Phase::Victory) {
        for (int i = 0; i < 112; ++i) {
            const float crowdX = 700.0F + static_cast<float>((i * 73) % 760);
            const float crowdY = 325.0F + static_cast<float>((i * 137) % 545);
            const float bob = std::sin(elapsedTime_ * 2.4F + static_cast<float>(i)) * 3.0F;
            const Color shirt = (i % 3 == 0) ? Color{206, 103, 91, 255}
                              : (i % 3 == 1) ? Color{218, 184, 92, 255}
                                             : Color{116, 152, 197, 255};
            DrawCircle(static_cast<int>(crowdX + bob), static_cast<int>(crowdY), 4.0F, shirt);
        }
        DrawText("VILLAGE PARTY - CROWD ESTIMATE: 1,000+", 760, 300, 17, Color{255, 238, 185, 255});
    }

    if (!gnomeStolen_ && phase_ == Phase::Preparation) {
        DrawCircleV(Vector2{395.0F, 365.0F}, 15.0F, Color{203, 75, 93, 255});
        DrawTriangle(Vector2{382.0F, 357.0F}, Vector2{408.0F, 357.0F}, Vector2{395.0F, 336.0F}, Color{194, 53, 77, 255});
        DrawText("LEFONDYAI'S GNOME", 335, 390, 14, WHITE);
    }

    if (player_) player_->Draw();
    if (pudzhik_) pudzhik_->Draw();
    if (tuzlim_) tuzlim_->Draw();
    for (const auto& enemy : omon_) enemy->Draw();
    if (babka_ && babka_->IsAlive()) babka_->Draw();
    if (ded_ && ded_->IsAlive()) ded_->Draw();
}

void Game::DrawHud() const {
    DrawRectangleGradientV(0, 0, GetScreenWidth(), 98, Color{12, 14, 19, 225}, Color{12, 14, 19, 0});
    DrawText(PhaseName(static_cast<int>(phase_)), 22, 15, 22, RAYWHITE);
    DrawText("WASD / arrows: move   SHIFT: sprint   F / left click: attack   E: interact", 22, 49, 16, LIGHTGRAY);

    const int barX = 22;
    const int barY = 78;
    constexpr int barWidth = 240;
    DrawRectangle(barX, barY, barWidth, 13, Color{34, 34, 38, 230});
    if (player_) {
        const float health = std::clamp(player_->GetHp() / player_->GetMaxHp(), 0.0F, 1.0F);
        DrawRectangle(barX, barY, static_cast<int>(static_cast<float>(barWidth) * health), 13, GREEN);
        DrawText(TextFormat("HP %.0f / %.0f", player_->GetHp(), player_->GetMaxHp()), barX + barWidth + 12, barY - 2, 16, WHITE);
        const int panicX = barX + barWidth + 120;
        DrawRectangle(panicX, barY, 140, 13, Color{34, 34, 38, 230});
        DrawRectangle(panicX, barY, static_cast<int>(140.0F * player_->GetPanicLevel() / 100.0F), 13, ORANGE);
        DrawText(TextFormat("PANIC %.0f%%", player_->GetPanicLevel()), panicX + 148, barY - 2, 16, WHITE);
    }
    if (phase_ == Phase::Preparation && interactionHintTimer_ > 0.0F) {
        DrawText("Get closer to the garden gnome to interact.", GetScreenWidth() / 2 - 180, GetScreenHeight() - 42, 18, YELLOW);
    }
    if (player_ && player_->IsBurning()) {
        DrawText("BURNING! Keep moving!", GetScreenWidth() - 250, 28, 20, ORANGE);
    }
    if (phase_ == Phase::Victory || phase_ == Phase::Defeat) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 145});
        const char* message = phase_ == Phase::Victory ? "THE PARTY BECOMES LEGEND" : "THE VILLAGE WINS THIS ROUND";
        DrawText(message, GetScreenWidth() / 2 - MeasureText(message, 32) / 2, GetScreenHeight() / 2 - 25, 32, WHITE);
        DrawText("Press ENTER or ESC to exit", GetScreenWidth() / 2 - 120, GetScreenHeight() / 2 + 25, 18, LIGHTGRAY);
    }
}

void Game::Render() {
    renderer_.BeginWorld(Color{36, 60, 47, 255});
    DrawWorld();
    renderer_.EndWorld();
    renderer_.BeginPresentation(GetHeatDistortionIntensity());
    DrawHud();
    renderer_.EndPresentation();
}
