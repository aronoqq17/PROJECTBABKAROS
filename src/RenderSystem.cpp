#include "RenderSystem.hpp"

#include <algorithm>

RenderSystem::~RenderSystem() {
    Shutdown();
}

bool RenderSystem::Initialize(int width, int height, const char* fragmentShaderPath) {
    if (width <= 0 || height <= 0) return false;
    RecreateTarget(width, height);
    if (!IsRenderTextureValid(target_)) return false;

    if (fragmentShaderPath != nullptr) {
        postShader_ = LoadShader(nullptr, fragmentShaderPath);
        shaderReady_ = IsShaderValid(postShader_);
        if (shaderReady_) {
            timeLocation_ = GetShaderLocation(postShader_, "u_time");
            intensityLocation_ = GetShaderLocation(postShader_, "u_intensity");
            resolutionLocation_ = GetShaderLocation(postShader_, "u_resolution");
        }
    }

    camera_.offset = Vector2{static_cast<float>(width) * 0.5F, static_cast<float>(height) * 0.5F};
    camera_.target = Vector2{0.0F, 0.0F};
    camera_.rotation = 0.0F;
    camera_.zoom = 1.0F;
    initialized_ = true;
    return true;
}

void RenderSystem::Shutdown() noexcept {
    if (shaderReady_) UnloadShader(postShader_);
    if (IsRenderTextureValid(target_)) UnloadRenderTexture(target_);
    shaderReady_ = false;
    initialized_ = false;
    target_ = RenderTexture2D{};
    postShader_ = Shader{};
}

void RenderSystem::RecreateTarget(int width, int height) {
    width = std::max(width, 1);
    height = std::max(height, 1);
    if (targetWidth_ == width && targetHeight_ == height && IsRenderTextureValid(target_)) return;
    if (IsRenderTextureValid(target_)) UnloadRenderTexture(target_);
    target_ = LoadRenderTexture(width, height);
    targetWidth_ = width;
    targetHeight_ = height;
    camera_.offset = Vector2{static_cast<float>(width) * 0.5F, static_cast<float>(height) * 0.5F};
}

void RenderSystem::BeginWorld(Color clearColor) {
    if (!initialized_) return;
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    if (width != targetWidth_ || height != targetHeight_) RecreateTarget(width, height);
    BeginTextureMode(target_);
    ClearBackground(clearColor);
    BeginMode2D(camera_);
}

void RenderSystem::EndWorld() {
    if (!initialized_) return;
    EndMode2D();
    EndTextureMode();
}

void RenderSystem::BeginPresentation(float distortionIntensity) {
    if (!initialized_) return;
    elapsedTime_ += GetFrameTime();
    const float intensity = std::clamp(distortionIntensity, 0.0F, 1.0F);
    BeginDrawing();
    ClearBackground(BLACK);
    if (shaderReady_) {
        if (timeLocation_ >= 0) SetShaderValue(postShader_, timeLocation_, &elapsedTime_, SHADER_UNIFORM_FLOAT);
        if (intensityLocation_ >= 0) SetShaderValue(postShader_, intensityLocation_, &intensity, SHADER_UNIFORM_FLOAT);
        const Vector2 resolution{static_cast<float>(targetWidth_), static_cast<float>(targetHeight_)};
        if (resolutionLocation_ >= 0) SetShaderValue(postShader_, resolutionLocation_, &resolution, SHADER_UNIFORM_VEC2);
        BeginShaderMode(postShader_);
    }

    const Rectangle source{0.0F, 0.0F, static_cast<float>(target_.texture.width), -static_cast<float>(target_.texture.height)};
    const Rectangle destination{0.0F, 0.0F, static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight())};
    DrawTexturePro(target_.texture, source, destination, Vector2{0.0F, 0.0F}, 0.0F, WHITE);
    if (shaderReady_) EndShaderMode();
}

void RenderSystem::EndPresentation() {
    if (initialized_) EndDrawing();
}

void RenderSystem::Follow(Vector2 worldPosition) noexcept {
    camera_.target = worldPosition;
}

Vector2 RenderSystem::ScreenToWorld(Vector2 screenPosition) const noexcept {
    return GetScreenToWorld2D(screenPosition, camera_);
}
