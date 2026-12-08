#include "RenderSystem.hpp"

#include <algorithm>
#include <cmath>

RenderSystem::~RenderSystem() { Shutdown(); }

bool RenderSystem::Initialize(int width, int height, const char* postFragmentShader,
                              const char* lightingVertexShader, const char* lightingFragmentShader) {
    if (width < 1 || height < 1) return false;
    RecreateTarget(width, height);
    if (!IsRenderTextureValid(target_)) return false;

    cubeModel_ = LoadModelFromMesh(GenMeshCube(1.0F, 1.0F, 1.0F));
    sphereModel_ = LoadModelFromMesh(GenMeshSphere(1.0F, 20, 28));
    cylinderModel_ = LoadModelFromMesh(GenMeshCylinder(1.0F, 1.0F, 24));
    torusModel_ = LoadModelFromMesh(GenMeshTorus(1.0F, 0.09F, 20, 12));

    if (lightingVertexShader != nullptr && lightingFragmentShader != nullptr) {
        lightingShader_ = LoadShader(lightingVertexShader, lightingFragmentShader);
        lightingShaderReady_ = IsShaderValid(lightingShader_);
    }
    if (lightingShaderReady_) {
        lightDirectionLocation_ = GetShaderLocation(lightingShader_, "u_sunDirection");
        cameraPositionLocation_ = GetShaderLocation(lightingShader_, "u_cameraPosition");
        fogColorLocation_ = GetShaderLocation(lightingShader_, "u_fogColor");
        fogDensityLocation_ = GetShaderLocation(lightingShader_, "u_fogDensity");
        ApplyLighting(cubeModel_);
        ApplyLighting(sphereModel_);
        ApplyLighting(cylinderModel_);
        ApplyLighting(torusModel_);
        const Vector3 sunDirection{-0.38F, 0.88F, -0.29F};
        const Vector3 fogColor{0.47F, 0.64F, 0.69F};
        const float fogDensity = 0.012F;
        if (lightDirectionLocation_ >= 0) SetShaderValue(lightingShader_, lightDirectionLocation_, &sunDirection, SHADER_UNIFORM_VEC3);
        if (fogColorLocation_ >= 0) SetShaderValue(lightingShader_, fogColorLocation_, &fogColor, SHADER_UNIFORM_VEC3);
        if (fogDensityLocation_ >= 0) SetShaderValue(lightingShader_, fogDensityLocation_, &fogDensity, SHADER_UNIFORM_FLOAT);
    }

    if (postFragmentShader != nullptr) {
        postShader_ = LoadShader(nullptr, postFragmentShader);
        postShaderReady_ = IsShaderValid(postShader_);
    }
    if (postShaderReady_) {
        postTimeLocation_ = GetShaderLocation(postShader_, "u_time");
        postIntensityLocation_ = GetShaderLocation(postShader_, "u_intensity");
        postResolutionLocation_ = GetShaderLocation(postShader_, "u_resolution");
    }

    camera_.position = Vector3{13.0F, 15.0F, 18.0F};
    camera_.target = Vector3{0.0F, 0.8F, 0.0F};
    camera_.up = Vector3{0.0F, 1.0F, 0.0F};
    camera_.fovy = 42.0F;
    camera_.projection = CAMERA_PERSPECTIVE;
    initialized_ = true;
    return true;
}

void RenderSystem::ApplyLighting(Model& model) {
    if (model.materialCount > 0) model.materials[0].shader = lightingShader_;
}

void RenderSystem::Shutdown() noexcept {
    if (IsModelValid(cubeModel_)) UnloadModel(cubeModel_);
    if (IsModelValid(sphereModel_)) UnloadModel(sphereModel_);
    if (IsModelValid(cylinderModel_)) UnloadModel(cylinderModel_);
    if (IsModelValid(torusModel_)) UnloadModel(torusModel_);
    if (postShaderReady_) UnloadShader(postShader_);
    if (lightingShaderReady_) UnloadShader(lightingShader_);
    if (IsRenderTextureValid(target_)) UnloadRenderTexture(target_);
    cubeModel_ = Model{};
    sphereModel_ = Model{};
    cylinderModel_ = Model{};
    torusModel_ = Model{};
    postShader_ = Shader{};
    lightingShader_ = Shader{};
    target_ = RenderTexture2D{};
    postShaderReady_ = false;
    lightingShaderReady_ = false;
    initialized_ = false;
}

void RenderSystem::RecreateTarget(int width, int height) {
    width = std::max(width, 1);
    height = std::max(height, 1);
    if (width == targetWidth_ && height == targetHeight_ && IsRenderTextureValid(target_)) return;
    if (IsRenderTextureValid(target_)) UnloadRenderTexture(target_);
    target_ = LoadRenderTexture(width, height);
    targetWidth_ = width;
    targetHeight_ = height;
    SetTextureFilter(target_.texture, TEXTURE_FILTER_BILINEAR);
}

void RenderSystem::BeginWorld(Color clearColor) {
    if (!initialized_) return;
    const int screenWidth = GetScreenWidth();
    const int screenHeight = GetScreenHeight();
    if (screenWidth != targetWidth_ || screenHeight != targetHeight_) RecreateTarget(screenWidth, screenHeight);
    if (lightingShaderReady_ && cameraPositionLocation_ >= 0) {
        SetShaderValue(lightingShader_, cameraPositionLocation_, &camera_.position, SHADER_UNIFORM_VEC3);
    }
    BeginTextureMode(target_);
    ClearBackground(clearColor);
    BeginMode3D(camera_);
}

void RenderSystem::EndWorld() {
    if (!initialized_) return;
    EndMode3D();
    EndTextureMode();
}

void RenderSystem::BeginPresentation(float heatIntensity) {
    if (!initialized_) return;
    elapsedTime_ += GetFrameTime();
    const float intensity = std::clamp(heatIntensity, 0.0F, 1.0F);
    BeginDrawing();
    ClearBackground(BLACK);
    if (postShaderReady_) {
        if (postTimeLocation_ >= 0) SetShaderValue(postShader_, postTimeLocation_, &elapsedTime_, SHADER_UNIFORM_FLOAT);
        if (postIntensityLocation_ >= 0) SetShaderValue(postShader_, postIntensityLocation_, &intensity, SHADER_UNIFORM_FLOAT);
        const Vector2 resolution{static_cast<float>(targetWidth_), static_cast<float>(targetHeight_)};
        if (postResolutionLocation_ >= 0) SetShaderValue(postShader_, postResolutionLocation_, &resolution, SHADER_UNIFORM_VEC2);
        BeginShaderMode(postShader_);
    }
    const Rectangle source{0.0F, 0.0F, static_cast<float>(target_.texture.width), -static_cast<float>(target_.texture.height)};
    const Rectangle destination{0.0F, 0.0F, static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight())};
    DrawTexturePro(target_.texture, source, destination, Vector2{0.0F, 0.0F}, 0.0F, WHITE);
    if (postShaderReady_) EndShaderMode();
}

void RenderSystem::EndPresentation() {
    if (initialized_) EndDrawing();
}

void RenderSystem::Follow(Vector3 focus) noexcept {
    camera_.target = Vector3{focus.x, 0.9F, focus.z};
    camera_.position = Vector3{focus.x + 13.0F, 15.5F, focus.z + 17.5F};
}

void RenderSystem::Box(Vector3 center, Vector3 size, Color tint, float yawDegrees) const {
    DrawModelEx(cubeModel_, center, Vector3{0.0F, 1.0F, 0.0F}, yawDegrees, size, tint);
}

void RenderSystem::BoxTilted(Vector3 center, Vector3 size, Color tint, Vector3 axis, float angleDegrees) const {
    DrawModelEx(cubeModel_, center, axis, angleDegrees, size, tint);
}

void RenderSystem::Ball(Vector3 center, Vector3 scale, Color tint) const {
    DrawModelEx(sphereModel_, center, Vector3{0.0F, 1.0F, 0.0F}, 0.0F, scale, tint);
}

void RenderSystem::Cylinder(Vector3 center, float radius, float height, Color tint) const {
    DrawModelEx(cylinderModel_, center, Vector3{0.0F, 1.0F, 0.0F}, 0.0F,
                Vector3{radius, height, radius}, tint);
}

void RenderSystem::CylinderBetween(Vector3 start, Vector3 end, float startRadius, float endRadius, Color tint) const {
    DrawCylinderEx(start, end, startRadius, endRadius, 16, tint);
}

void RenderSystem::Torus(Vector3 center, float radius, float tubeRadius, Color tint) const {
    const float thicknessScale = tubeRadius / 0.09F;
    DrawModelEx(torusModel_, center, Vector3{0.0F, 1.0F, 0.0F}, 0.0F,
                Vector3{radius, thicknessScale, radius}, tint);
}

void RenderSystem::GroundPlane(Vector3 center, Vector2 size, Color tint) const {
    DrawPlane(center, size, tint);
}

void RenderSystem::DrawCone(Vector3 base, Vector3 direction, float height, float radius, Color tint) const {
    const float magnitude = std::sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (magnitude <= 0.001F) return;
    const Vector3 end{base.x + direction.x / magnitude * height,
                      base.y + direction.y / magnitude * height,
                      base.z + direction.z / magnitude * height};
    DrawCylinderEx(base, end, radius, 0.015F, 18, tint);
}
