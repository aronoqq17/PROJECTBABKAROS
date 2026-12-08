#include "Character.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr float kPi = 3.14159265358979323846F;

float Length(Vector2 value) noexcept {
    return std::sqrt(value.x * value.x + value.y * value.y);
}

Vector2 Normalize(Vector2 value) noexcept {
    const float length = Length(value);
    if (length <= 0.001F) return Vector2{0.0F, 0.0F};
    return Vector2{value.x / length, value.y / length};
}

Vector2 Subtract(Vector2 a, Vector2 b) noexcept {
    return Vector2{a.x - b.x, a.y - b.y};
}

void MoveToward(Vector2& position, Vector2& velocity, Vector2 target, float speed,
                float deltaTime, float stopDistance) {
    const Vector2 offset = Subtract(target, position);
    const float distance = Length(offset);
    if (distance <= stopDistance || distance <= 0.001F) {
        velocity = Vector2{0.0F, 0.0F};
        return;
    }
    velocity = Normalize(offset);
    position.x += velocity.x * speed * deltaTime;
    position.y += velocity.y * speed * deltaTime;
}
} // namespace

Character::Character(std::string name, Vector2 position, float maxHp, float panicLevel)
    : name_(std::move(name)), position_(position), hp_(std::max(1.0F, maxHp)),
      maxHp_(std::max(1.0F, maxHp)), panicLevel_(std::clamp(panicLevel, 0.0F, 100.0F)) {}

float Character::DistanceTo(Vector2 point) const noexcept {
    const float dx = position_.x - point.x;
    const float dy = position_.y - point.y;
    return std::sqrt(dx * dx + dy * dy);
}

void Character::SetPanicLevel(float value) noexcept {
    panicLevel_ = std::clamp(value, 0.0F, 100.0F);
}

void Character::TakeDamage(float amount) {
    if (amount <= 0.0F || !std::isfinite(amount) || !IsAlive()) return;
    hp_ = std::max(0.0F, hp_ - amount);
    panicLevel_ = std::clamp(panicLevel_ + amount * 0.8F, 0.0F, 100.0F);
}

void Character::Draw() const {
    DrawCircleV(position_, radius_, GRAY);
    DrawHealthBar(RED);
}

void Character::DrawHealthBar(Color color) const {
    constexpr float width = 48.0F;
    constexpr float height = 6.0F;
    const float ratio = std::clamp(hp_ / maxHp_, 0.0F, 1.0F);
    const Rectangle background{position_.x - width / 2.0F, position_.y - radius_ - 15.0F, width, height};
    DrawRectangleRec(background, Color{28, 20, 20, 210});
    DrawRectangle(static_cast<int>(background.x), static_cast<int>(background.y),
                  static_cast<int>(width * ratio), static_cast<int>(height), color);
}

PlayerKasyan::PlayerKasyan(Vector2 position) : Character("Касьян", position, 120.0F, 12.0F) {
    radius_ = 17.0F;
}

void PlayerKasyan::Update(float deltaTime, Vector2 /*targetPosition*/) {
    attackCooldown_ = std::max(0.0F, attackCooldown_ - deltaTime);
    burnTimer_ = std::max(0.0F, burnTimer_ - deltaTime);
    if (burnTimer_ > 0.0F) {
        burnDamageTimer_ += deltaTime;
        while (burnDamageTimer_ >= 0.75F && IsAlive()) {
            burnDamageTimer_ -= 0.75F;
            Character::TakeDamage(2.0F);
        }
    } else {
        burnDamageTimer_ = 0.0F;
    }

    const Vector2 direction = Normalize(moveInput_);
    velocity_ = direction;
    const float speed = GetSpeed() * (1.0F - panicLevel_ * 0.0012F);
    position_.x += velocity_.x * speed * deltaTime;
    position_.y += velocity_.y * speed * deltaTime;
    const float panicChange = sprinting_ ? 8.0F : -1.8F;
    SetPanicLevel(panicLevel_ + panicChange * deltaTime);
}

void PlayerKasyan::Draw() const {
    const Color body = IsBurning() ? Color{255, 105, 48, 255} : Color{63, 155, 237, 255};
    DrawCircleV(position_, radius_, body);
    DrawCircle(static_cast<int>(position_.x), static_cast<int>(position_.y - 4.0F), 7, Color{238, 190, 142, 255});
    DrawText("K", static_cast<int>(position_.x - 5.0F), static_cast<int>(position_.y + 14.0F), 15, WHITE);
    DrawHealthBar(GREEN);
    if (IsBurning()) {
        DrawCircleLines(static_cast<int>(position_.x), static_cast<int>(position_.y), radius_ + 5.0F, ORANGE);
    }
}

void PlayerKasyan::TakeDamage(float amount) {
    Character::TakeDamage(amount);
}

void PlayerKasyan::ApplyBurning(float durationSeconds) noexcept {
    if (burnTimer_ <= 0.0F) burnDamageTimer_ = 0.0F;
    burnTimer_ = std::max(burnTimer_, std::max(0.0F, durationSeconds));
}

float PlayerKasyan::GetAttackDamage() const noexcept {
    // Panic makes Kasyan hit harder, but is also a liability for movement.
    return 22.0F + panicLevel_ * 0.08F;
}

AllyPudzhik::AllyPudzhik(Vector2 position) : Character("Пуджик", position, 185.0F, 0.0F) {
    radius_ = 22.0F;
}

void AllyPudzhik::Update(float deltaTime, Vector2 targetPosition) {
    attackCooldown_ = std::max(0.0F, attackCooldown_ - deltaTime);
    MoveToward(position_, velocity_, targetPosition, 105.0F, deltaTime, 48.0F);
}

void AllyPudzhik::Draw() const {
    DrawCircleV(position_, radius_, Color{190, 111, 61, 255});
    DrawCircle(static_cast<int>(position_.x), static_cast<int>(position_.y - 5.0F), 8, Color{235, 188, 145, 255});
    DrawText("P", static_cast<int>(position_.x - 5.0F), static_cast<int>(position_.y + 15.0F), 16, WHITE);
    DrawHealthBar(ORANGE);
}

void AllyPudzhik::TakeDamage(float amount) {
    // The barbecue tank's passive reduces incoming damage by one third.
    Character::TakeDamage(amount * 0.67F);
}

AllyTuzlim::AllyTuzlim(Vector2 position) : Character("Тузлим", position, 95.0F, 0.0F) {
    radius_ = 16.0F;
}

void AllyTuzlim::Update(float deltaTime, Vector2 targetPosition) {
    attackCooldown_ = std::max(0.0F, attackCooldown_ - deltaTime);
    MoveToward(position_, velocity_, targetPosition, 145.0F, deltaTime, 72.0F);
}

void AllyTuzlim::Draw() const {
    DrawCircleLines(static_cast<int>(position_.x), static_cast<int>(position_.y), GetAuraRadius(), Color{255, 218, 79, 55});
    DrawCircleV(position_, radius_, Color{233, 188, 48, 255});
    DrawCircle(static_cast<int>(position_.x), static_cast<int>(position_.y - 4.0F), 7, Color{237, 196, 153, 255});
    DrawText("T", static_cast<int>(position_.x - 5.0F), static_cast<int>(position_.y + 13.0F), 15, WHITE);
    DrawHealthBar(YELLOW);
}

BossBabka::BossBabka(Vector2 position) : Character("Бабка", position, 420.0F, 0.0F) {
    radius_ = 27.0F;
}

void BossBabka::Update(float deltaTime, Vector2 targetPosition) {
    if (flameTimer_ > 0.0F) {
        flameTimer_ = std::max(0.0F, flameTimer_ - deltaTime);
        return;
    }
    attackTimer_ = std::max(0.0F, attackTimer_ - deltaTime);
    MoveToward(position_, velocity_, targetPosition, 38.0F, deltaTime, GetAttackRadius() * 0.54F);
    if (attackTimer_ <= 0.0F && DistanceTo(targetPosition) <= GetAttackRadius()) {
        flameTimer_ = 1.35F;
        attackTimer_ = 3.4F;
    }
}

void BossBabka::Draw() const {
    DrawCircleV(position_, radius_, Color{122, 31, 45, 255});
    DrawCircle(static_cast<int>(position_.x), static_cast<int>(position_.y - 8.0F), 12, Color{224, 183, 144, 255});
    DrawText("Б", static_cast<int>(position_.x - 6.0F), static_cast<int>(position_.y + 14.0F), 17, WHITE);
    if (IsFlameActive()) {
        DrawCircleLines(static_cast<int>(position_.x), static_cast<int>(position_.y), GetAttackRadius(), Color{255, 80, 25, 105});
        DrawLineEx(position_, Vector2{position_.x - 95.0F, position_.y + 45.0F}, 18.0F, Color{255, 88, 16, 160});
    }
    DrawHealthBar(MAROON);
}

BossDed::BossDed(Vector2 position) : Character("Дед", position, 520.0F, 0.0F) {
    radius_ = 30.0F;
}

void BossDed::Update(float deltaTime, Vector2 targetPosition) {
    const float distance = DistanceTo(targetPosition);
    if (firingTimer_ > 0.0F) {
        firingTimer_ = std::max(0.0F, firingTimer_ - deltaTime);
        return;
    }
    MoveToward(position_, velocity_, targetPosition, 26.0F, deltaTime, GetAttackRadius() * 0.66F);
    if (distance < GetAttackRadius()) {
        spinUp_ = std::min(1.25F, spinUp_ + deltaTime);
        if (spinUp_ >= 1.25F) {
            firingTimer_ = 1.8F;
            spinUp_ = 0.3F; // the motor has to spool up again between bursts
        }
    } else {
        spinUp_ = std::max(0.0F, spinUp_ - deltaTime * 0.8F);
    }
}

void BossDed::Draw() const {
    DrawCircleV(position_, radius_, Color{71, 75, 85, 255});
    DrawCircleLines(static_cast<int>(position_.x), static_cast<int>(position_.y), radius_ + 5.0F, Color{165, 171, 181, 255});
    DrawText("Д", static_cast<int>(position_.x - 6.0F), static_cast<int>(position_.y + 16.0F), 17, WHITE);
    const float meterWidth = 58.0F;
    DrawRectangle(static_cast<int>(position_.x - meterWidth / 2.0F), static_cast<int>(position_.y - 48.0F),
                  static_cast<int>(meterWidth), 5, DARKGRAY);
    DrawRectangle(static_cast<int>(position_.x - meterWidth / 2.0F), static_cast<int>(position_.y - 48.0F),
                  static_cast<int>(meterWidth * std::clamp(spinUp_ / 1.25F, 0.0F, 1.0F)), 5, ORANGE);
    if (IsFiring()) {
        DrawCircleLines(static_cast<int>(position_.x), static_cast<int>(position_.y), GetAttackRadius(), Color{255, 35, 35, 110});
    }
    DrawHealthBar(GRAY);
}

EnemyCharacter::EnemyCharacter(std::string name, Vector2 position)
    : Character(std::move(name), position, 72.0F, 0.0F) {
    radius_ = 18.0F;
}

void EnemyCharacter::Update(float deltaTime, Vector2 targetPosition) {
    attackCooldown_ = std::max(0.0F, attackCooldown_ - deltaTime);
    MoveToward(position_, velocity_, targetPosition, 76.0F, deltaTime, GetAttackRange() * 0.72F);
}

void EnemyCharacter::Draw() const {
    DrawCircleV(position_, radius_, Color{82, 105, 120, 255});
    DrawRectangle(static_cast<int>(position_.x - 10.0F), static_cast<int>(position_.y - 2.0F), 20, 8, Color{37, 48, 57, 255});
    DrawText("O", static_cast<int>(position_.x - 5.0F), static_cast<int>(position_.y + 12.0F), 15, WHITE);
    DrawHealthBar(SKYBLUE);
}
