#include "Character.hpp"

#include "RenderSystem.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr float kPi = 3.14159265358979323846F;

float LengthXZ(Vector3 v) noexcept { return std::sqrt(v.x * v.x + v.z * v.z); }
Vector3 Add(Vector3 a, Vector3 b) noexcept { return Vector3{a.x + b.x, a.y + b.y, a.z + b.z}; }
Vector3 Subtract(Vector3 a, Vector3 b) noexcept { return Vector3{a.x - b.x, a.y - b.y, a.z - b.z}; }
Vector3 Scale(Vector3 v, float s) noexcept { return Vector3{v.x * s, v.y * s, v.z * s}; }
Vector3 NormalizeXZ(Vector3 v) noexcept {
    const float length = LengthXZ(v);
    return length > 0.001F ? Vector3{v.x / length, 0.0F, v.z / length} : Vector3{0.0F, 0.0F, 0.0F};
}
Vector3 At(Vector3 origin, float x, float y, float z) noexcept {
    return Vector3{origin.x + x, origin.y + y, origin.z + z};
}

void DrawShadow(RenderSystem& r, Vector3 p, float sx, float sz) {
    r.Ball(Vector3{p.x, 0.045F, p.z}, Vector3{sx, 0.035F, sz}, Color{24, 31, 30, 95});
}

void DrawLimb(RenderSystem& r, Vector3 a, Vector3 b, float radius, Color color) {
    r.CylinderBetween(a, b, radius, radius * 0.82F, color);
    r.Ball(b, Vector3{radius * 1.55F, radius * 1.55F, radius * 1.55F}, color);
}

void DrawFace(RenderSystem& r, Vector3 head, float width, Color skin, Color hair, bool beard = false) {
    r.Ball(head, Vector3{width, width * 1.12F, width * 0.91F}, skin);
    r.Ball(At(head, 0.0F, width * 0.81F, 0.0F), Vector3{width * 1.03F, width * 0.48F, width * 0.92F}, hair);
    r.Ball(At(head, 0.0F, -width * 0.24F, width * 0.88F), Vector3{width * 0.14F, width * 0.13F, width * 0.19F}, skin);
    for (float eyeX : {-0.32F, 0.32F}) {
        r.Ball(At(head, eyeX * width, 0.12F * width, width * 0.83F),
               Vector3{width * 0.12F, width * 0.105F, width * 0.08F}, Color{31, 29, 25, 255});
        r.Ball(At(head, eyeX * width, 0.12F * width, width * 0.89F),
               Vector3{width * 0.045F, width * 0.045F, width * 0.025F}, WHITE);
    }
    r.CylinderBetween(At(head, -width * 0.38F, -width * 0.58F, width * 0.56F),
                      At(head, width * 0.38F, -width * 0.58F, width * 0.56F), width * 0.045F, width * 0.045F,
                      Color{103, 38, 42, 255});
    if (beard) {
        r.Ball(At(head, 0.0F, -width * 0.68F, width * 0.53F),
               Vector3{width * 0.76F, width * 0.7F, width * 0.5F}, hair);
    }
}

void MoveToward(Vector3& position, Vector3& velocity, float& yaw, Vector3 target,
                float speed, float deltaTime, float stopDistance) {
    Vector3 direction = Subtract(target, position);
    const float distance = LengthXZ(direction);
    if (distance <= stopDistance || distance <= 0.001F) {
        velocity = Vector3{0.0F, 0.0F, 0.0F};
        return;
    }
    direction = NormalizeXZ(direction);
    velocity = direction;
    position.x += direction.x * speed * deltaTime;
    position.z += direction.z * speed * deltaTime;
    yaw = std::atan2(direction.x, direction.z) * RAD2DEG;
}

Vector3 Forward(float yawDegrees) {
    const float angle = yawDegrees * DEG2RAD;
    return Vector3{std::sin(angle), 0.0F, std::cos(angle)};
}
} // namespace

Character::Character(std::string name, Vector3 position, float maxHp, float panicLevel)
    : name_(std::move(name)), position_(position), hp_(std::max(1.0F, maxHp)),
      maxHp_(std::max(1.0F, maxHp)), panicLevel_(std::clamp(panicLevel, 0.0F, 100.0F)) {}

float Character::DistanceTo(Vector3 point) const noexcept { return LengthXZ(Subtract(position_, point)); }

void Character::SetPanicLevel(float value) noexcept { panicLevel_ = std::clamp(value, 0.0F, 100.0F); }

void Character::TakeDamage(float amount) {
    if (amount <= 0.0F || !std::isfinite(amount) || !IsAlive()) return;
    hp_ = std::max(0.0F, hp_ - amount);
    panicLevel_ = std::clamp(panicLevel_ + amount * 0.8F, 0.0F, 100.0F);
}

void Character::Draw(RenderSystem& r, float /*timeSeconds*/) const {
    DrawShadow(r, position_, 0.5F, 0.36F);
    r.Ball(At(position_, 0.0F, 0.95F, 0.0F), Vector3{0.4F, 0.72F, 0.34F}, GRAY);
    DrawHealthBar3D(r, RED);
}

void Character::DrawHealthBar3D(RenderSystem& r, Color color, float height) const {
    const float ratio = std::clamp(hp_ / maxHp_, 0.0F, 1.0F);
    const Vector3 center{position_.x, height, position_.z};
    r.Box(center, Vector3{1.2F, 0.075F, 0.09F}, Color{25, 27, 28, 235});
    if (ratio > 0.0F) {
        const float fillWidth = 1.16F * ratio;
        r.Box(Vector3{center.x - (1.16F - fillWidth) * 0.5F, height + 0.01F, center.z - 0.005F},
              Vector3{fillWidth, 0.06F, 0.07F}, color);
    }
}

PlayerKasyan::PlayerKasyan(Vector3 position) : Character("Kasyan", position, 120.0F, 12.0F) {}

void PlayerKasyan::Update(float dt, Vector3 /*target*/) {
    attackCooldown_ = std::max(0.0F, attackCooldown_ - dt);
    burnTimer_ = std::max(0.0F, burnTimer_ - dt);
    if (burnTimer_ > 0.0F) {
        burnDamageTimer_ += dt;
        while (burnDamageTimer_ >= 0.75F && IsAlive()) {
            burnDamageTimer_ -= 0.75F;
            Character::TakeDamage(2.0F);
        }
    } else burnDamageTimer_ = 0.0F;

    const float inputLength = std::sqrt(moveInput_.x * moveInput_.x + moveInput_.y * moveInput_.y);
    const float normalizer = inputLength > 1.0F ? inputLength : 1.0F;
    const float speed = GetSpeed() * (1.0F - panicLevel_ * 0.0011F);
    velocity_ = Vector3{moveInput_.x / normalizer, 0.0F, moveInput_.y / normalizer};
    position_.x += velocity_.x * speed * dt;
    position_.z += velocity_.z * speed * dt;
    if (LengthXZ(velocity_) > 0.01F) yaw_ = std::atan2(velocity_.x, velocity_.z) * RAD2DEG;
    SetPanicLevel(panicLevel_ + (sprinting_ ? 8.5F : -1.9F) * dt);
}

void PlayerKasyan::Draw(RenderSystem& r, float time) const {
    const float movement = std::min(1.0F, LengthXZ(velocity_));
    const float stride = std::sin(time * (sprinting_ ? 13.0F : 9.0F)) * 0.17F * movement;
    const float bob = std::abs(std::sin(time * 9.0F)) * 0.055F * movement;
    const Vector3 p = At(position_, 0.0F, bob, 0.0F);
    const Color jacket = IsBurning() ? Color{188, 72, 39, 255} : Color{47, 98, 166, 255};
    DrawShadow(r, position_, 0.48F, 0.35F);

    // Layered jacket, hoodie, zipper, cuffs, shirt hem, and backpack make a
    // readable, fully volumetric streetwear silhouette from every camera angle.
    r.Box(At(p, 0.0F, 1.03F, 0.0F), Vector3{0.65F, 0.73F, 0.4F}, jacket);
    r.Box(At(p, 0.0F, 0.68F, 0.015F), Vector3{0.62F, 0.12F, 0.41F}, Color{32, 48, 65, 255});
    r.Box(At(p, 0.0F, 1.02F, 0.213F), Vector3{0.035F, 0.52F, 0.022F}, Color{183, 189, 194, 255});
    r.Box(At(p, 0.0F, 1.36F, 0.0F), Vector3{0.25F, 0.18F, 0.28F}, Color{36, 43, 54, 255});
    r.Box(At(p, -0.42F, 1.03F, -0.04F), Vector3{0.21F, 0.49F, 0.34F}, Color{42, 56, 71, 255}, -yaw_);
    r.Box(At(p, -0.42F, 0.79F, -0.04F), Vector3{0.25F, 0.13F, 0.37F}, Color{177, 63, 52, 255});
    r.Box(At(p, -0.12F, 1.08F, 0.222F), Vector3{0.10F, 0.08F, 0.025F}, Color{224, 190, 91, 255});
    r.Box(At(p, 0.13F, 1.08F, 0.222F), Vector3{0.10F, 0.08F, 0.025F}, Color{224, 190, 91, 255});

    const Vector3 leftHip = At(p, -0.19F, 0.59F, 0.0F);
    const Vector3 rightHip = At(p, 0.19F, 0.59F, 0.0F);
    DrawLimb(r, leftHip, At(leftHip, -0.035F, -0.37F + stride, 0.0F), 0.14F, Color{41, 48, 59, 255});
    DrawLimb(r, rightHip, At(rightHip, 0.035F, -0.37F - stride, 0.0F), 0.14F, Color{41, 48, 59, 255});
    r.Box(At(p, -0.23F, 0.08F, 0.10F), Vector3{0.31F, 0.16F, 0.43F}, Color{32, 33, 37, 255}, -yaw_);
    r.Box(At(p, 0.23F, 0.08F, 0.10F), Vector3{0.31F, 0.16F, 0.43F}, Color{32, 33, 37, 255}, -yaw_);

    const Vector3 shoulderL = At(p, -0.39F, 1.27F, 0.0F);
    const Vector3 shoulderR = At(p, 0.39F, 1.27F, 0.0F);
    DrawLimb(r, shoulderL, At(shoulderL, -0.09F, -0.27F + stride, 0.10F), 0.105F, jacket);
    DrawLimb(r, shoulderR, At(shoulderR, 0.08F, -0.25F - stride, 0.12F), 0.105F, jacket);
    r.Ball(At(p, -0.49F, 0.91F + stride, 0.10F), Vector3{0.12F, 0.12F, 0.12F}, Color{226, 175, 135, 255});
    r.Ball(At(p, 0.47F, 0.93F - stride, 0.12F), Vector3{0.12F, 0.12F, 0.12F}, Color{226, 175, 135, 255});

    const Vector3 head = At(p, 0.0F, 1.66F, 0.015F);
    DrawFace(r, head, 0.24F, Color{226, 178, 137, 255}, Color{45, 37, 31, 255});
    r.Ball(At(head, 0.0F, 0.245F, 0.0F), Vector3{0.26F, 0.075F, 0.25F}, Color{45, 37, 31, 255});
    r.Box(At(head, 0.0F, -0.32F, 0.0F), Vector3{0.13F, 0.12F, 0.19F}, Color{36, 51, 67, 255});
    if (IsBurning()) {
        for (int i = 0; i < 5; ++i) {
            const float flicker = 0.10F + 0.06F * std::sin(time * 19.0F + static_cast<float>(i));
            r.Ball(At(p, std::sin(time * 11.0F + i) * 0.37F, 1.0F + flicker, std::cos(time * 13.0F + i) * 0.26F),
                   Vector3{0.13F, 0.24F + flicker, 0.13F}, i % 2 == 0 ? ORANGE : GOLD);
        }
    }
    DrawHealthBar3D(r, GREEN, 2.32F);
}

void PlayerKasyan::TakeDamage(float amount) { Character::TakeDamage(amount); }
void PlayerKasyan::ApplyBurning(float seconds) noexcept {
    if (burnTimer_ <= 0.0F) burnDamageTimer_ = 0.0F;
    burnTimer_ = std::max(burnTimer_, std::max(0.0F, seconds));
}
float PlayerKasyan::GetAttackDamage() const noexcept { return 23.0F + panicLevel_ * 0.075F; }

AllyPudzhik::AllyPudzhik(Vector3 position) : Character("Pudzhik", position, 190.0F) {}
void AllyPudzhik::Update(float dt, Vector3 target) {
    attackCooldown_ = std::max(0.0F, attackCooldown_ - dt);
    MoveToward(position_, velocity_, yaw_, target, 3.4F, dt, 1.7F);
}
void AllyPudzhik::TakeDamage(float amount) { Character::TakeDamage(amount * 0.64F); }

void AllyPudzhik::Draw(RenderSystem& r, float time) const {
    const float bob = 0.025F * std::sin(time * 3.0F);
    const Vector3 p = At(position_, 0.0F, bob, 0.0F);
    const Color shirt{124, 74, 44, 255};
    DrawShadow(r, position_, 0.68F, 0.52F);
    r.Ball(At(p, 0.0F, 1.0F, 0.0F), Vector3{0.60F, 0.58F, 0.48F}, shirt);
    r.Ball(At(p, 0.0F, 0.88F, 0.28F), Vector3{0.49F, 0.42F, 0.27F}, Color{179, 111, 70, 255});
    r.Box(At(p, 0.0F, 0.69F, 0.0F), Vector3{0.82F, 0.18F, 0.56F}, Color{77, 47, 34, 255});
    for (int stripe = -2; stripe <= 2; ++stripe) {
        r.Box(At(p, static_cast<float>(stripe) * 0.13F, 0.72F, 0.291F),
              Vector3{0.035F, 0.13F, 0.025F}, Color{223, 187, 130, 255});
    }
    r.Ball(At(p, 0.0F, 1.65F, 0.05F), Vector3{0.35F, 0.36F, 0.33F}, Color{228, 184, 147, 255});
    DrawFace(r, At(p, 0.0F, 1.66F, 0.045F), 0.27F, Color{228, 184, 147, 255}, Color{78, 55, 39, 255}, true);
    r.Ball(At(p, 0.0F, 1.95F, 0.03F), Vector3{0.36F, 0.11F, 0.33F}, Color{189, 43, 40, 255});
    r.Box(At(p, -0.45F, 1.17F, 0.04F), Vector3{0.18F, 0.46F, 0.2F}, shirt, -yaw_);
    r.Box(At(p, 0.45F, 1.17F, 0.04F), Vector3{0.18F, 0.46F, 0.2F}, shirt, yaw_);
    r.Ball(At(p, -0.45F, 0.91F, 0.04F), Vector3{0.15F, 0.14F, 0.15F}, Color{225, 179, 139, 255});
    r.Ball(At(p, 0.46F, 0.91F, 0.04F), Vector3{0.15F, 0.14F, 0.15F}, Color{225, 179, 139, 255});
    // His prized shashlik skewer is a small, fully 3D animated prop.
    const float kebabBob = 0.06F * std::sin(time * 5.0F);
    r.CylinderBetween(At(p, 0.48F, 0.94F, 0.10F), At(p, 0.72F, 1.48F + kebabBob, 0.12F), 0.025F, 0.015F, LIGHTGRAY);
    for (int i = 0; i < 4; ++i) {
        r.Ball(At(p, 0.55F + 0.035F * i, 1.05F + 0.12F * i + kebabBob, 0.12F),
               Vector3{0.10F, 0.09F, 0.10F}, Color{138, 55, 34, 255});
    }
    DrawHealthBar3D(r, ORANGE, 2.25F);
}

AllyTuzlim::AllyTuzlim(Vector3 position) : Character("Tuzlim", position, 98.0F) {}
void AllyTuzlim::Update(float dt, Vector3 target) {
    attackCooldown_ = std::max(0.0F, attackCooldown_ - dt);
    MoveToward(position_, velocity_, yaw_, target, 4.1F, dt, 2.7F);
}

void AllyTuzlim::Draw(RenderSystem& r, float time) const {
    const float step = std::sin(time * 8.5F) * 0.12F * std::min(1.0F, LengthXZ(velocity_));
    DrawShadow(r, position_, 0.42F, 0.32F);
    r.Torus(Vector3{position_.x, 0.07F, position_.z}, GetAuraRadius(), 0.035F, Color{239, 188, 70, 110});
    r.Box(At(position_, 0.0F, 1.03F, 0.0F), Vector3{0.50F, 0.78F, 0.33F}, Color{201, 162, 50, 255});
    r.Box(At(position_, 0.0F, 0.68F, 0.0F), Vector3{0.53F, 0.16F, 0.35F}, Color{43, 49, 56, 255});
    r.Box(At(position_, 0.0F, 1.05F, 0.177F), Vector3{0.12F, 0.12F, 0.03F}, Color{231, 204, 115, 255});
    DrawLimb(r, At(position_, -0.15F, 0.62F, 0.0F), At(position_, -0.17F, 0.20F + step, 0.04F), 0.105F, Color{52, 60, 68, 255});
    DrawLimb(r, At(position_, 0.15F, 0.62F, 0.0F), At(position_, 0.17F, 0.20F - step, 0.04F), 0.105F, Color{52, 60, 68, 255});
    r.Box(At(position_, -0.17F, 0.08F, 0.12F), Vector3{0.25F, 0.15F, 0.36F}, Color{37, 37, 40, 255});
    r.Box(At(position_, 0.17F, 0.08F, 0.12F), Vector3{0.25F, 0.15F, 0.36F}, Color{37, 37, 40, 255});
    DrawLimb(r, At(position_, -0.29F, 1.33F, 0.0F), At(position_, -0.42F, 1.08F + step, 0.13F), 0.09F, Color{201, 162, 50, 255});
    DrawLimb(r, At(position_, 0.29F, 1.33F, 0.0F), At(position_, 0.39F, 1.19F, 0.20F), 0.09F, Color{201, 162, 50, 255});
    DrawFace(r, At(position_, 0.0F, 1.65F, 0.02F), 0.22F, Color{225, 178, 139, 255}, Color{53, 44, 37, 255});
    r.Box(At(position_, 0.0F, 1.66F, 0.215F), Vector3{0.42F, 0.075F, 0.055F}, Color{27, 30, 35, 255});
    r.Box(At(position_, -0.055F, 1.26F, 0.40F), Vector3{0.22F, 0.17F, 0.28F}, Color{36, 42, 47, 255}, -yaw_);
    r.CylinderBetween(At(position_, -0.03F, 1.18F, 0.48F), At(position_, 0.0F, 1.18F, 0.76F), 0.11F, 0.16F, Color{44, 49, 53, 255});
    r.CylinderBetween(At(position_, 0.0F, 1.18F, 0.76F), At(position_, 0.0F, 1.18F, 0.82F), 0.16F, 0.08F, Color{191, 57, 45, 255});
    DrawHealthBar3D(r, YELLOW, 2.15F);
}

BossBabka::BossBabka(Vector3 position) : Character("Babka", position, 430.0F) {}
void BossBabka::Update(float dt, Vector3 target) {
    if (flameTimer_ > 0.0F) flameTimer_ = std::max(0.0F, flameTimer_ - dt);
    else {
        attackTimer_ = std::max(0.0F, attackTimer_ - dt);
        MoveToward(position_, velocity_, yaw_, target, 1.35F, dt, GetAttackRadius() * 0.53F);
        if (attackTimer_ <= 0.0F && DistanceTo(target) <= GetAttackRadius()) {
            flameTimer_ = 1.4F;
            attackTimer_ = 3.1F;
        }
    }
}

void BossBabka::Draw(RenderSystem& r, float time) const {
    const Vector3 p = position_;
    const Color dress{103, 35, 45, 255};
    const Color skin{204, 161, 126, 255};
    DrawShadow(r, p, 0.73F, 0.56F);
    // Shawl, apron, patterned hem, hunch, and a heavily detailed face.
    r.Ball(At(p, 0.0F, 1.03F, 0.0F), Vector3{0.55F, 0.76F, 0.46F}, dress);
    r.Box(At(p, 0.0F, 0.54F, 0.0F), Vector3{0.95F, 0.18F, 0.67F}, Color{77, 27, 37, 255});
    r.Box(At(p, 0.0F, 0.99F, 0.25F), Vector3{0.48F, 0.56F, 0.12F}, Color{130, 105, 81, 255});
    for (int i = -2; i <= 2; ++i) {
        r.Ball(At(p, i * 0.12F, 0.62F, 0.35F), Vector3{0.035F, 0.035F, 0.03F}, Color{211, 170, 97, 255});
    }
    r.Ball(At(p, 0.0F, 1.68F, 0.04F), Vector3{0.36F, 0.34F, 0.32F}, skin);
    DrawFace(r, At(p, 0.0F, 1.69F, 0.055F), 0.265F, skin, Color{191, 190, 176, 255});
    r.Ball(At(p, 0.0F, 1.97F, 0.02F), Vector3{0.43F, 0.18F, 0.39F}, Color{102, 39, 52, 255});
    r.Ball(At(p, 0.0F, 2.04F, 0.05F), Vector3{0.31F, 0.08F, 0.31F}, Color{199, 167, 109, 255});
    r.Ball(At(p, -0.31F, 1.62F, 0.0F), Vector3{0.10F, 0.16F, 0.11F}, skin);
    r.Ball(At(p, 0.31F, 1.62F, 0.0F), Vector3{0.10F, 0.16F, 0.11F}, skin);
    DrawLimb(r, At(p, -0.43F, 1.28F, 0.0F), At(p, -0.62F, 0.94F, 0.18F), 0.14F, dress);
    DrawLimb(r, At(p, 0.43F, 1.28F, 0.0F), At(p, 0.51F, 1.05F, 0.38F), 0.14F, dress);
    r.Ball(At(p, -0.62F, 0.92F, 0.18F), Vector3{0.15F, 0.14F, 0.15F}, skin);
    r.Ball(At(p, 0.51F, 1.02F, 0.4F), Vector3{0.15F, 0.14F, 0.15F}, skin);
    // Copper fuel tank, leather straps, regulator, braided hose, and custom nozzle.
    r.Cylinder(At(p, 0.0F, 1.15F, -0.43F), 0.28F, 0.78F, Color{123, 77, 45, 255});
    r.Cylinder(At(p, 0.0F, 1.58F, -0.43F), 0.18F, 0.12F, Color{184, 127, 58, 255});
    r.Box(At(p, 0.0F, 1.17F, -0.14F), Vector3{0.10F, 0.75F, 0.10F}, Color{75, 54, 46, 255}, yaw_);
    r.CylinderBetween(At(p, -0.14F, 1.43F, -0.43F), At(p, 0.37F, 1.02F, 0.18F), 0.055F, 0.045F, Color{62, 58, 50, 255});
    r.CylinderBetween(At(p, 0.43F, 1.04F, 0.40F), At(p, 0.57F, 1.05F, 1.07F), 0.09F, 0.12F, Color{45, 49, 47, 255});
    r.CylinderBetween(At(p, 0.57F, 1.05F, 1.07F), At(p, 0.57F, 1.05F, 1.36F), 0.14F, 0.06F, Color{190, 104, 42, 255});
    r.Ball(At(p, 0.57F, 1.05F, 1.35F), Vector3{0.08F, 0.08F, 0.08F}, Color{47, 43, 39, 255});
    if (IsFlameActive()) {
        const Vector3 f = Forward(yaw_);
        for (int i = 0; i < 12; ++i) {
            const float travel = 0.9F + static_cast<float>(i) * 0.29F;
            const float wiggle = std::sin(time * 23.0F + static_cast<float>(i) * 1.7F) * 0.27F;
            const Vector3 flame{p.x + f.x * travel + f.z * wiggle,
                                1.03F + std::sin(time * 17.0F + i) * 0.12F,
                                p.z + f.z * travel - f.x * wiggle};
            const float size = 0.36F - static_cast<float>(i) * 0.012F;
            r.Ball(flame, Vector3{size, size * 0.78F, size}, i % 3 == 0 ? Color{255, 213, 69, 215} : Color{250, 87, 22, 190});
        }
    }
    DrawHealthBar3D(r, MAROON, 2.38F);
}

BossDed::BossDed(Vector3 position) : Character("Ded", position, 540.0F) {}
void BossDed::Update(float dt, Vector3 target) {
    if (firingTimer_ > 0.0F) firingTimer_ = std::max(0.0F, firingTimer_ - dt);
    else {
        const float distance = DistanceTo(target);
        MoveToward(position_, velocity_, yaw_, target, 0.95F, dt, GetAttackRadius() * 0.67F);
        if (distance < GetAttackRadius()) {
            spinUp_ = std::min(1.3F, spinUp_ + dt);
            if (spinUp_ >= 1.3F) {
                firingTimer_ = 1.8F;
                spinUp_ = 0.27F;
            }
        } else spinUp_ = std::max(0.0F, spinUp_ - dt * 0.8F);
    }
}

void BossDed::Draw(RenderSystem& r, float time) const {
    const Vector3 p = position_;
    const Color armor{73, 82, 90, 255};
    const Color edge{142, 153, 156, 255};
    const Vector3 f = Forward(yaw_);
    const Vector3 right{f.z, 0.0F, -f.x};
    DrawShadow(r, p, 0.90F, 0.72F);
    r.Torus(Vector3{p.x, 0.08F, p.z}, GetAttackRadius(), 0.065F,
            IsFiring() ? Color{232, 42, 35, 140} : Color{94, 103, 111, 70});
    r.Ball(At(p, 0.0F, 1.25F, 0.0F), Vector3{0.70F, 0.84F, 0.57F}, armor);
    r.Box(At(p, 0.0F, 1.4F, 0.38F), Vector3{0.97F, 0.70F, 0.32F}, Color{62, 72, 80, 255}, -yaw_);
    for (float y : {1.15F, 1.42F, 1.69F}) {
        r.Box(At(p, 0.0F, y, 0.56F), Vector3{0.84F, 0.045F, 0.04F}, edge, -yaw_);
    }
    r.Ball(At(p, 0.0F, 2.14F, 0.02F), Vector3{0.39F, 0.35F, 0.37F}, armor);
    r.Box(At(p, 0.0F, 2.08F, 0.31F), Vector3{0.55F, 0.18F, 0.16F}, Color{37, 43, 48, 255}, -yaw_);
    r.Box(At(p, 0.0F, 2.1F, 0.40F), Vector3{0.36F, 0.07F, 0.035F}, Color{225, 70, 45, 255}, -yaw_);
    r.Ball(At(p, 0.0F, 2.49F, 0.0F), Vector3{0.42F, 0.13F, 0.40F}, Color{51, 58, 62, 255});
    r.Ball(At(p, 0.0F, 2.57F, 0.0F), Vector3{0.15F, 0.08F, 0.15F}, Color{190, 51, 44, 255});
    for (float side : {-1.0F, 1.0F}) {
        r.Ball(At(p, side * 0.72F, 1.69F, 0.0F), Vector3{0.34F, 0.36F, 0.38F}, edge);
        r.Box(At(p, side * 0.47F, 1.21F, 0.60F), Vector3{0.25F, 0.24F, 0.18F}, Color{46, 52, 58, 255});
        r.Box(At(p, side * 0.36F, 0.56F, 0.0F), Vector3{0.29F, 0.24F, 0.33F}, Color{48, 54, 59, 255});
        r.Ball(At(p, side * 0.37F, 0.07F, 0.11F), Vector3{0.31F, 0.16F, 0.42F}, Color{32, 35, 39, 255});
        r.Box(At(p, side * 0.72F, 1.17F, 0.38F), Vector3{0.35F, 0.35F, 0.45F}, armor);
        r.CylinderBetween(At(p, side * 0.66F, 1.17F, 0.54F), At(p, side * 0.33F, 1.12F, 0.92F), 0.16F, 0.14F, armor);
        r.Ball(At(p, side * 0.33F, 1.11F, 0.93F), Vector3{0.18F, 0.16F, 0.18F}, Color{42, 43, 42, 255});
    }
    // Tactical belt, magazine pouches, buckles, ammunition bandolier and hoses.
    r.Box(At(p, 0.0F, 0.83F, 0.0F), Vector3{1.05F, 0.18F, 0.66F}, Color{42, 44, 43, 255});
    for (int i = -2; i <= 2; ++i) {
        r.Box(At(p, i * 0.18F, 0.78F, 0.36F), Vector3{0.13F, 0.20F, 0.14F}, Color{119, 89, 48, 255});
    }
    for (int i = 0; i < 7; ++i) {
        r.Ball(At(p, -0.48F + i * 0.16F, 1.78F + std::sin(i * 0.7F) * 0.13F, 0.45F),
               Vector3{0.065F, 0.065F, 0.07F}, Color{198, 155, 70, 255});
    }
    r.Box(At(p, 0.0F, 1.46F, -0.51F), Vector3{0.69F, 0.78F, 0.20F}, Color{56, 61, 64, 255});
    // Six-barrel rotating minigun assembly with feed drum and hand grips.
    const Vector3 receiver = At(p, 0.0F, 1.13F, 0.95F);
    r.Box(receiver, Vector3{0.55F, 0.34F, 0.65F}, Color{48, 52, 53, 255}, -yaw_);
    r.Cylinder(At(receiver, 0.0F, 0.0F, -0.27F), 0.28F, 0.34F, Color{94, 88, 68, 255});
    const float spinAngle = IsFiring() ? time * 16.0F : time * (0.4F + spinUp_ * 5.0F);
    for (int barrel = 0; barrel < 6; ++barrel) {
        const float angle = spinAngle + static_cast<float>(barrel) * (2.0F * kPi / 6.0F);
        const float offsetY = std::cos(angle) * 0.19F;
        const float offsetSide = std::sin(angle) * 0.19F;
        const Vector3 base{receiver.x + right.x * offsetSide, receiver.y + offsetY, receiver.z + right.z * offsetSide};
        const Vector3 tip{base.x + f.x * 1.08F, base.y, base.z + f.z * 1.08F};
        r.CylinderBetween(base, tip, 0.064F, 0.052F, barrel % 2 == 0 ? Color{39, 43, 46, 255} : edge);
        r.Ball(tip, Vector3{0.058F, 0.058F, 0.058F}, Color{19, 23, 25, 255});
    }
    r.CylinderBetween(At(receiver, -0.27F, -0.21F, -0.03F), At(receiver, -0.32F, -0.55F, 0.19F), 0.075F, 0.06F, Color{47, 47, 44, 255});
    if (IsFiring()) {
        for (int i = 0; i < 7; ++i) {
            const float t = 0.2F + static_cast<float>(i) * 0.25F;
            r.Ball(Vector3{receiver.x + f.x * (1.4F + t), receiver.y + std::sin(time * 40.0F + i) * 0.11F,
                           receiver.z + f.z * (1.4F + t)}, Vector3{0.13F, 0.12F, 0.16F},
                   i % 2 == 0 ? Color{255, 177, 49, 205} : Color{202, 50, 30, 190});
        }
    }
    // Visible wind-up arc over his shoulder.
    r.Torus(At(p, 0.0F, 2.72F + std::min(0.3F, spinUp_ * 0.2F), 0.0F), 0.30F + spinUp_ * 0.22F,
            0.035F, Color{236, 111, 46, 190});
    DrawHealthBar3D(r, GRAY, 2.95F);
}

EnemyCharacter::EnemyCharacter(std::string name, Vector3 position) : Character(std::move(name), position, 76.0F) {}
void EnemyCharacter::Update(float dt, Vector3 target) {
    attackCooldown_ = std::max(0.0F, attackCooldown_ - dt);
    MoveToward(position_, velocity_, yaw_, target, 2.65F, dt, GetAttackRange() * 0.7F);
}

void EnemyCharacter::Draw(RenderSystem& r, float time) const {
    const Vector3 p = position_;
    DrawShadow(r, p, 0.53F, 0.39F);
    const Color uniform{49, 73, 91, 255};
    r.Box(At(p, 0.0F, 1.05F, 0.0F), Vector3{0.62F, 0.72F, 0.39F}, uniform);
    r.Box(At(p, 0.0F, 0.69F, 0.0F), Vector3{0.66F, 0.12F, 0.43F}, Color{31, 43, 51, 255});
    r.Box(At(p, 0.0F, 1.04F, 0.205F), Vector3{0.24F, 0.36F, 0.04F}, Color{64, 86, 100, 255});
    r.Ball(At(p, 0.0F, 1.69F, 0.0F), Vector3{0.28F, 0.27F, 0.27F}, Color{199, 158, 125, 255});
    r.Ball(At(p, 0.0F, 1.91F, 0.0F), Vector3{0.33F, 0.14F, 0.34F}, Color{43, 54, 62, 255});
    r.Box(At(p, 0.0F, 1.66F, 0.25F), Vector3{0.38F, 0.13F, 0.07F}, Color{25, 32, 37, 255});
    r.Ball(At(p, 0.0F, 1.65F, 0.294F), Vector3{0.30F, 0.075F, 0.025F}, Color{104, 154, 168, 255});
    for (float side : {-1.0F, 1.0F}) {
        DrawLimb(r, At(p, side * 0.34F, 1.31F, 0.0F), At(p, side * 0.42F, 0.99F, 0.12F), 0.10F, uniform);
        DrawLimb(r, At(p, side * 0.17F, 0.64F, 0.0F), At(p, side * 0.18F, 0.20F, 0.0F), 0.12F, Color{37, 48, 57, 255});
        r.Box(At(p, side * 0.18F, 0.42F, 0.19F), Vector3{0.29F, 0.20F, 0.12F}, Color{39, 56, 67, 255});
        r.Ball(At(p, side * 0.42F, 0.96F, 0.12F), Vector3{0.11F, 0.12F, 0.11F}, Color{192, 148, 113, 255});
    }
    // Segmented clear riot shield, edge rails, rivets and a carried baton.
    r.Box(At(p, -0.54F, 1.05F, 0.36F), Vector3{0.10F, 0.90F, 0.59F}, Color{117, 152, 162, 170}, -yaw_);
    r.Box(At(p, -0.54F, 1.05F, 0.665F), Vector3{0.12F, 0.90F, 0.035F}, Color{171, 189, 186, 230}, -yaw_);
    for (float y : {0.69F, 1.40F}) r.Box(At(p, -0.54F, y, 0.67F), Vector3{0.13F, 0.035F, 0.04F}, Color{58, 69, 72, 255});
    r.CylinderBetween(At(p, 0.48F, 0.91F, 0.13F), At(p, 0.55F, 0.56F, 0.34F), 0.045F, 0.045F, Color{42, 40, 36, 255});
    r.Ball(At(p, 0.25F, 1.06F, 0.22F), Vector3{0.11F, 0.11F, 0.09F}, Color{210, 177, 80, 255});
    DrawHealthBar3D(r, SKYBLUE, 2.23F);
    (void)time;
}
