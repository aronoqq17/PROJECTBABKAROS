#pragma once

#include <raylib.h>

class RenderSystem final {
public:
    RenderSystem() = default;
    ~RenderSystem();
    RenderSystem(const RenderSystem&) = delete;
    RenderSystem& operator=(const RenderSystem&) = delete;

    bool Initialize(int width, int height, const char* postFragmentShader,
                    const char* lightingVertexShader, const char* lightingFragmentShader);
    void Shutdown() noexcept;
    void BeginWorld(Color clearColor = Color{113, 164, 194, 255});
    void EndWorld();
    void BeginPresentation(float heatIntensity);
    void EndPresentation();
    void Follow(Vector3 focus) noexcept;

    // Reusable mesh primitives. Models are allocated once and drawn with a
    // directional-lighting shader; all actor and set dressing geometry is 3D.
    void Box(Vector3 center, Vector3 size, Color tint, float yawDegrees = 0.0F) const;
    void BoxTilted(Vector3 center, Vector3 size, Color tint, Vector3 axis, float angleDegrees) const;
    void Ball(Vector3 center, Vector3 scale, Color tint) const;
    void Cylinder(Vector3 center, float radius, float height, Color tint) const;
    void CylinderBetween(Vector3 start, Vector3 end, float startRadius, float endRadius, Color tint) const;
    void Torus(Vector3 center, float radius, float tubeRadius, Color tint) const;
    void GroundPlane(Vector3 center, Vector2 size, Color tint) const;
    void DrawCone(Vector3 base, Vector3 direction, float height, float radius, Color tint) const;
    [[nodiscard]] Camera3D GetCamera() const noexcept { return camera_; }

private:
    Camera3D camera_{};
    RenderTexture2D target_{};
    Shader postShader_{};
    Shader lightingShader_{};
    Model cubeModel_{};
    Model sphereModel_{};
    Model cylinderModel_{};
    Model torusModel_{};
    int postTimeLocation_ = -1;
    int postIntensityLocation_ = -1;
    int postResolutionLocation_ = -1;
    int lightDirectionLocation_ = -1;
    int cameraPositionLocation_ = -1;
    int fogColorLocation_ = -1;
    int fogDensityLocation_ = -1;
    int targetWidth_ = 0;
    int targetHeight_ = 0;
    float elapsedTime_ = 0.0F;
    bool initialized_ = false;
    bool postShaderReady_ = false;
    bool lightingShaderReady_ = false;

    void RecreateTarget(int width, int height);
    void ApplyLighting(Model& model);
};
