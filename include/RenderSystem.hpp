#pragma once

#include <raylib.h>

class RenderSystem final {
public:
    RenderSystem() = default;
    ~RenderSystem();

    RenderSystem(const RenderSystem&) = delete;
    RenderSystem& operator=(const RenderSystem&) = delete;

    bool Initialize(int width, int height, const char* fragmentShaderPath);
    void Shutdown() noexcept;
    void BeginWorld(Color clearColor = Color{28, 42, 42, 255});
    void EndWorld();
    void BeginPresentation(float distortionIntensity);
    void EndPresentation();
    void Follow(Vector2 worldPosition) noexcept;
    [[nodiscard]] Vector2 ScreenToWorld(Vector2 screenPosition) const noexcept;
    [[nodiscard]] Camera2D& GetCamera() noexcept { return camera_; }

private:
    Camera2D camera_{};
    RenderTexture2D target_{};
    Shader postShader_{};
    int timeLocation_ = -1;
    int intensityLocation_ = -1;
    int resolutionLocation_ = -1;
    int targetWidth_ = 0;
    int targetHeight_ = 0;
    float elapsedTime_ = 0.0F;
    bool initialized_ = false;
    bool shaderReady_ = false;

    void RecreateTarget(int width, int height);
};
