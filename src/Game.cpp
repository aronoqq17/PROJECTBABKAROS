#include "Game.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

#ifndef BABKAROS_ASSET_DIR
#define BABKAROS_ASSET_DIR "assets"
#endif

namespace {
float DistanceXZ(Vector3 a, Vector3 b) noexcept {
    const float dx = a.x - b.x;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dz * dz);
}
Vector3 Offset(Vector3 p, float x, float y, float z) noexcept { return Vector3{p.x + x, p.y + y, p.z + z}; }

const char* PhaseName(int phase) noexcept {
    switch (phase) {
        case 0: return "PREPARATION  |  Find Lefondyai's gnome  [E]";
        case 1: return "THE PARTY  |  Hold the yard and clear the OMON squad";
        case 2: return "FINAL ENCOUNTER  |  Babka and Ded have arrived";
        case 3: return "VICTORY  |  The village will tell this story for years";
        default: return "DEFEAT  |  Press ENTER or ESC to leave";
    }
}

void DrawTree(RenderSystem& r, Vector3 p, float scale, float time, int seed) {
    const float sway = std::sin(time * 0.55F + static_cast<float>(seed)) * 1.5F;
    r.Cylinder(Offset(p, 0.0F, 1.15F * scale, 0.0F), 0.23F * scale, 2.3F * scale, Color{91, 62, 39, 255});
    r.CylinderBetween(Offset(p, 0.0F, 1.05F * scale, 0.0F), Offset(p, -0.75F * scale, 2.5F * scale, 0.02F),
                      0.13F * scale, 0.065F * scale, Color{102, 69, 42, 255});
    r.CylinderBetween(Offset(p, 0.0F, 1.25F * scale, 0.0F), Offset(p, 0.72F * scale, 2.8F * scale, -0.08F),
                      0.13F * scale, 0.06F * scale, Color{102, 69, 42, 255});
    const Color leaves[]{Color{46, 99, 57, 255}, Color{63, 119, 63, 255}, Color{54, 109, 74, 255}};
    r.Ball(Offset(p, sway * 0.04F, 3.1F * scale, 0.0F), Vector3{1.22F * scale, 1.30F * scale, 1.15F * scale}, leaves[seed % 3]);
    r.Ball(Offset(p, -0.55F * scale, 2.83F * scale, 0.22F * scale), Vector3{0.76F * scale, 0.82F * scale, 0.77F * scale}, leaves[(seed + 1) % 3]);
    r.Ball(Offset(p, 0.55F * scale, 2.93F * scale, -0.17F * scale), Vector3{0.82F * scale, 0.88F * scale, 0.81F * scale}, leaves[(seed + 2) % 3]);
    for (int fruit = 0; fruit < 3; ++fruit) {
        const float angle = static_cast<float>(fruit) * 2.1F + static_cast<float>(seed);
        r.Ball(Offset(p, std::cos(angle) * 0.72F * scale, (2.7F + fruit % 2) * scale,
                       std::sin(angle) * 0.72F * scale), Vector3{0.09F * scale, 0.10F * scale, 0.09F * scale},
               fruit % 2 == 0 ? Color{199, 61, 38, 255} : Color{223, 173, 53, 255});
    }
}

void DrawLantern(RenderSystem& r, Vector3 p, float time) {
    r.Cylinder(Offset(p, 0.0F, 1.35F, 0.0F), 0.055F, 2.7F, Color{63, 53, 42, 255});
    r.Box(Offset(p, 0.0F, 2.62F, 0.0F), Vector3{0.42F, 0.08F, 0.42F}, Color{48, 45, 40, 255});
    r.Box(Offset(p, 0.0F, 2.38F, 0.0F), Vector3{0.25F, 0.36F, 0.25F}, Color{215, 157, 65, 140});
    r.Ball(Offset(p, 0.0F, 2.38F, 0.0F), Vector3{0.16F, 0.23F, 0.16F}, Color{255, 190, 91, 135});
    r.Ball(Offset(p, 0.0F, 2.38F, 0.0F), Vector3{0.33F, 0.42F, 0.33F}, Color{245, 164, 72, static_cast<unsigned char>(42 + 12 * std::sin(time * 3.0F))});
}

void DrawHouse(RenderSystem& r, Vector3 c) {
    const Color log{130, 78, 46, 255};
    const Color darkLog{94, 55, 36, 255};
    r.Box(Offset(c, 0.0F, 0.12F, 0.0F), Vector3{10.4F, 0.3F, 8.2F}, Color{84, 73, 51, 255});
    r.Box(Offset(c, 0.0F, 1.60F, 0.0F), Vector3{9.3F, 3.0F, 7.0F}, log);
    for (int level = 0; level < 9; ++level) {
        const float y = 0.35F + static_cast<float>(level) * 0.31F;
        const float inset = level % 2 == 0 ? 0.0F : 0.07F;
        r.CylinderBetween(Offset(c, -4.78F + inset, y, -3.60F), Offset(c, 4.78F - inset, y, -3.60F), 0.14F, 0.14F, darkLog);
        r.CylinderBetween(Offset(c, -4.78F + inset, y, 3.60F), Offset(c, 4.78F - inset, y, 3.60F), 0.14F, 0.14F, darkLog);
        r.CylinderBetween(Offset(c, -4.70F, y, -3.53F), Offset(c, -4.70F, y, 3.53F), 0.13F, 0.13F, log);
        r.CylinderBetween(Offset(c, 4.70F, y, -3.53F), Offset(c, 4.70F, y, 3.53F), 0.13F, 0.13F, log);
    }
    // Two broad roof slopes are individually rotated meshes, with layered
    // shingles, a ridge cap, carved fascia and exposed rafters.
    r.BoxTilted(Offset(c, 0.0F, 4.10F, -1.70F), Vector3{11.0F, 0.34F, 4.75F}, Color{81, 38, 37, 255}, Vector3{1, 0, 0}, -31.0F);
    r.BoxTilted(Offset(c, 0.0F, 4.10F, 1.70F), Vector3{11.0F, 0.34F, 4.75F}, Color{93, 44, 38, 255}, Vector3{1, 0, 0}, 31.0F);
    for (int row = 0; row < 4; ++row) {
        for (int x = -4; x <= 4; ++x) {
            const float xx = static_cast<float>(x) * 1.05F;
            const float zz = 0.55F + static_cast<float>(row) * 0.82F;
            const float yy = 5.13F - static_cast<float>(row) * 0.42F;
            r.BoxTilted(Offset(c, xx, yy, -zz), Vector3{0.94F, 0.07F, 0.77F},
                        (row + x) % 2 == 0 ? Color{119, 53, 43, 255} : Color{101, 43, 39, 255}, Vector3{1, 0, 0}, -31.0F);
            r.BoxTilted(Offset(c, xx, yy, zz), Vector3{0.94F, 0.07F, 0.77F},
                        (row + x) % 2 == 0 ? Color{129, 59, 45, 255} : Color{106, 47, 39, 255}, Vector3{1, 0, 0}, 31.0F);
        }
    }
    r.CylinderBetween(Offset(c, -5.55F, 2.54F, -3.5F), Offset(c, 5.55F, 2.54F, -3.5F), 0.12F, 0.12F, darkLog);
    r.CylinderBetween(Offset(c, -5.55F, 2.54F, 3.5F), Offset(c, 5.55F, 2.54F, 3.5F), 0.12F, 0.12F, darkLog);
    // Front porch, carved posts, handrail, threshold and a battered door.
    r.Box(Offset(c, 0.0F, 0.09F, 5.0F), Vector3{5.4F, 0.22F, 2.0F}, Color{119, 78, 48, 255});
    for (float x : {-2.4F, 2.4F}) {
        r.Cylinder(Offset(c, x, 1.5F, 5.6F), 0.12F, 2.9F, Color{93, 56, 37, 255});
        for (int band = 0; band < 4; ++band) r.Box(Offset(c, x, 0.45F + band * 0.54F, 5.6F), Vector3{0.23F, 0.035F, 0.23F}, Color{187, 133, 72, 255});
    }
    r.Box(Offset(c, 0.0F, 1.24F, 3.56F), Vector3{1.45F, 2.4F, 0.15F}, Color{62, 39, 30, 255});
    r.Box(Offset(c, -0.37F, 1.23F, 3.66F), Vector3{0.52F, 2.15F, 0.04F}, Color{103, 62, 38, 255});
    r.Ball(Offset(c, 0.48F, 1.21F, 3.72F), Vector3{0.08F, 0.08F, 0.08F}, Color{208, 164, 69, 255});
    for (float x : {-3.0F, 3.0F}) {
        r.Box(Offset(c, x, 2.11F, 3.58F), Vector3{1.25F, 1.15F, 0.15F}, Color{39, 46, 43, 255});
        r.Box(Offset(c, x, 2.11F, 3.69F), Vector3{0.12F, 1.28F, 0.08F}, Color{179, 135, 82, 255});
        r.Box(Offset(c, x, 2.11F, 3.69F), Vector3{1.28F, 0.12F, 0.08F}, Color{179, 135, 82, 255});
        r.Box(Offset(c, x, 2.10F, 3.70F), Vector3{0.10F, 1.0F, 0.05F}, Color{79, 135, 151, 255});
    }
    r.Cylinder(Offset(c, 3.7F, 3.45F, -1.5F), 0.46F, 3.5F, Color{74, 59, 48, 255});
    r.Box(Offset(c, 3.7F, 5.2F, -1.5F), Vector3{1.15F, 0.20F, 1.15F}, Color{67, 47, 40, 255});
}

void DrawPartySetDressing(RenderSystem& r, float time) {
    // Long plank table loaded with village-party leftovers, bottles, dishes,
    // cups and a grease-dark brazier. Everything is modeled in world space.
    const Vector3 table{3.0F, 0.0F, -3.0F};
    r.Box(Offset(table, 0.0F, 0.98F, 0.0F), Vector3{5.6F, 0.18F, 1.55F}, Color{115, 74, 43, 255});
    for (float x : {-2.35F, 2.35F}) for (float z : {-0.53F, 0.53F}) {
        r.Box(Offset(table, x, 0.48F, z), Vector3{0.16F, 0.96F, 0.16F}, Color{80, 53, 36, 255});
    }
    r.Box(Offset(table, 0.0F, 0.55F, 1.13F), Vector3{5.0F, 0.16F, 0.52F}, Color{100, 66, 41, 255});
    r.Box(Offset(table, 0.0F, 0.70F, 1.32F), Vector3{5.0F, 0.16F, 0.14F}, Color{100, 66, 41, 255});
    for (int plate = 0; plate < 4; ++plate) {
        const float x = -1.9F + static_cast<float>(plate) * 1.15F;
        r.Cylinder(Offset(table, x, 1.09F, 0.08F), 0.36F, 0.035F, Color{202, 194, 170, 255});
        for (int bite = 0; bite < 3; ++bite) {
            r.Ball(Offset(table, x - 0.12F + bite * 0.12F, 1.17F, 0.08F + (bite % 2) * 0.11F),
                   Vector3{0.105F, 0.065F, 0.10F}, bite % 2 == 0 ? Color{147, 69, 42, 255} : Color{190, 133, 65, 255});
        }
    }
    for (int bottle = 0; bottle < 7; ++bottle) {
        const float x = -2.45F + static_cast<float>(bottle) * 0.77F;
        const float z = (bottle % 2 == 0) ? -0.43F : 0.42F;
        const Color glass = bottle % 3 == 0 ? Color{74, 117, 68, 255} : Color{139, 86, 45, 255};
        r.Cylinder(Offset(table, x, 1.28F, z), 0.105F, 0.45F, glass);
        r.Cylinder(Offset(table, x, 1.54F, z), 0.055F, 0.13F, glass);
        r.Ball(Offset(table, x, 1.62F, z), Vector3{0.06F, 0.035F, 0.06F}, Color{191, 162, 86, 255});
        r.Box(Offset(table, x, 1.30F, z + 0.10F), Vector3{0.10F, 0.14F, 0.015F}, Color{224, 213, 169, 255});
    }
    for (int cup = 0; cup < 5; ++cup) {
        r.Cylinder(Offset(table, -2.1F + cup * 0.88F, 1.12F, -0.18F), 0.085F, 0.16F,
                   cup % 2 == 0 ? Color{210, 199, 168, 255} : Color{198, 170, 114, 255});
    }
    // Hand-built charcoal grill, coals, heat shimmer and skewers.
    const Vector3 grill{8.0F, 0.0F, -4.0F};
    r.Box(Offset(grill, 0.0F, 0.56F, 0.0F), Vector3{2.2F, 0.68F, 1.0F}, Color{48, 45, 40, 255});
    r.Box(Offset(grill, 0.0F, 0.94F, 0.0F), Vector3{2.38F, 0.12F, 1.14F}, Color{85, 81, 71, 255});
    for (float x : {-0.84F, -0.42F, 0.0F, 0.42F, 0.84F}) {
        r.CylinderBetween(Offset(grill, x, 1.08F, -0.4F), Offset(grill, x, 1.08F, 0.4F), 0.028F, 0.028F, Color{177, 166, 142, 255});
        r.Ball(Offset(grill, x, 1.14F + 0.045F * std::sin(time * 5.0F + x), 0.0F),
               Vector3{0.15F, 0.105F, 0.16F}, Color{139, 61, 38, 255});
    }
    for (int coal = 0; coal < 9; ++coal) {
        r.Ball(Offset(grill, -0.8F + (coal % 5) * 0.38F, 0.91F, -0.25F + (coal / 5) * 0.42F),
               Vector3{0.13F, 0.045F, 0.13F}, coal % 2 == 0 ? Color{231, 89, 28, 190} : Color{68, 53, 45, 255});
    }
    for (float legX : {-0.8F, 0.8F}) {
        r.CylinderBetween(Offset(grill, legX, 0.2F, -0.32F), Offset(grill, legX * 1.2F, 0.0F, -0.46F), 0.06F, 0.04F, DARKGRAY);
        r.CylinderBetween(Offset(grill, legX, 0.2F, 0.32F), Offset(grill, legX * 1.2F, 0.0F, 0.46F), 0.06F, 0.04F, DARKGRAY);
    }
    // Two tall Soviet-era PA stacks with speaker cones, knobs and lit LEDs.
    for (float x : {-5.2F, -0.7F}) {
        const Vector3 speaker{x, 0.0F, 2.2F};
        r.Box(Offset(speaker, 0.0F, 1.22F, 0.0F), Vector3{1.48F, 2.45F, 0.82F}, Color{42, 43, 40, 255});
        r.Box(Offset(speaker, 0.0F, 1.22F, 0.43F), Vector3{1.34F, 2.27F, 0.06F}, Color{59, 59, 53, 255});
        for (float y : {0.66F, 1.75F}) {
            r.Ball(Offset(speaker, 0.0F, y, 0.50F), Vector3{0.43F, 0.43F, 0.08F}, Color{22, 25, 25, 255});
            r.Torus(Offset(speaker, 0.0F, y, 0.57F), 0.37F, 0.035F, Color{141, 129, 103, 255});
            r.Ball(Offset(speaker, 0.0F, y, 0.59F), Vector3{0.12F, 0.12F, 0.05F}, Color{93, 96, 92, 255});
        }
        for (int led = 0; led < 3; ++led) {
            r.Ball(Offset(speaker, -0.39F + led * 0.39F, 2.27F, 0.49F), Vector3{0.055F, 0.055F, 0.035F},
                   (led == 1 && std::sin(time * 9.0F) > 0.0F) ? RED : Color{191, 173, 112, 255});
        }
    }
    // Strung festival bulbs arc above the yard on real 3D cable segments.
    const Vector3 cableA{-8.0F, 4.2F, 1.0F};
    const Vector3 cableB{11.0F, 4.2F, 1.0F};
    r.CylinderBetween(cableA, cableB, 0.018F, 0.018F, Color{34, 37, 35, 255});
    for (int bulb = 0; bulb < 12; ++bulb) {
        const float t = static_cast<float>(bulb) / 11.0F;
        const float y = 4.15F - 0.65F * std::sin(t * 3.14159F);
        const float x = cableA.x + (cableB.x - cableA.x) * t;
        r.CylinderBetween(Vector3{x, y, 1.0F}, Vector3{x, y - 0.24F, 1.0F}, 0.018F, 0.018F, Color{43, 43, 39, 255});
        r.Ball(Vector3{x, y - 0.32F, 1.0F}, Vector3{0.105F, 0.15F, 0.105F},
               (bulb + static_cast<int>(time * 2.0F)) % 3 == 0 ? Color{255, 196, 84, 220} : Color{239, 135, 79, 205});
    }
    // Party debris and overturned chairs around the lawn.
    for (int trash = 0; trash < 18; ++trash) {
        const float x = -5.0F + static_cast<float>((trash * 31) % 160) * 0.1F;
        const float z = 4.0F + static_cast<float>((trash * 17) % 90) * 0.1F;
        if (x > 7.0F && x < 19.0F) continue;
        r.Cylinder(Vector3{x, 0.08F, z}, 0.08F, 0.16F, trash % 2 == 0 ? Color{104, 134, 81, 255} : Color{172, 146, 104, 255});
    }
    for (float x : {-2.0F, 10.7F}) {
        const Vector3 chair{x, 0.0F, 5.3F};
        r.Box(Offset(chair, 0.0F, 0.58F, 0.0F), Vector3{0.9F, 0.13F, 0.95F}, Color{165, 77, 48, 255}, 13.0F);
        r.BoxTilted(Offset(chair, 0.0F, 1.05F, -0.38F), Vector3{0.9F, 0.95F, 0.12F}, Color{147, 67, 45, 255}, Vector3{1, 0, 0}, -12.0F);
        for (float side : {-0.34F, 0.34F}) {
            r.CylinderBetween(Offset(chair, side, 0.0F, -0.31F), Offset(chair, side, 0.66F, 0.35F), 0.035F, 0.035F, DARKGRAY);
            r.CylinderBetween(Offset(chair, side, 0.0F, 0.39F), Offset(chair, side, 1.47F, -0.37F), 0.035F, 0.035F, DARKGRAY);
        }
    }
}

void DrawZaporizhets(RenderSystem& r, Vector3 c, float time) {
    const Color red{145, 47, 35, 255};
    // The party's tiny farm tractor is nose-down in the pool, wheels and hood
    // half submerged, with a detailed cabin, exhaust, grille and lamps.
    r.Box(Offset(c, 0.0F, 0.56F, 0.0F), Vector3{3.1F, 0.88F, 1.82F}, red, -13.0F);
    r.Box(Offset(c, 0.0F, 1.22F, -0.15F), Vector3{1.95F, 0.95F, 1.45F}, Color{104, 45, 35, 255}, -13.0F);
    r.Box(Offset(c, 0.0F, 1.24F, -0.89F), Vector3{2.55F, 0.53F, 0.24F}, Color{60, 64, 63, 255}, -13.0F);
    r.Box(Offset(c, 0.0F, 1.25F, -1.03F), Vector3{0.32F, 0.38F, 0.08F}, Color{162, 174, 169, 255});
    for (float x : {-1.25F, 1.25F}) {
        r.Ball(Offset(c, x, 0.35F, 0.0F), Vector3{0.64F, 0.64F, 0.34F}, Color{30, 34, 34, 255});
        r.Torus(Offset(c, x, 0.35F, 0.15F), 0.40F, 0.07F, Color{78, 81, 77, 255});
        r.Ball(Offset(c, x, 0.35F, 0.335F), Vector3{0.20F, 0.20F, 0.05F}, Color{144, 145, 130, 255});
    }
    r.Box(Offset(c, 0.0F, 0.86F, 1.02F), Vector3{2.2F, 0.15F, 0.16F}, Color{55, 58, 55, 255});
    r.Box(Offset(c, -0.9F, 1.30F, 0.10F), Vector3{0.12F, 0.82F, 1.24F}, Color{73, 49, 39, 255});
    r.Box(Offset(c, 0.9F, 1.30F, 0.10F), Vector3{0.12F, 0.82F, 1.24F}, Color{73, 49, 39, 255});
    r.CylinderBetween(Offset(c, 0.75F, 1.85F, -0.5F), Offset(c, 0.75F, 2.55F, -0.5F), 0.07F, 0.07F, Color{54, 52, 47, 255});
    for (int ripple = 0; ripple < 3; ++ripple) {
        const float phase = time * 0.6F + ripple * 1.8F;
        r.Torus(Offset(c, 0.0F, 0.20F + ripple * 0.02F, 0.25F), 2.0F + 0.22F * std::sin(phase), 0.018F, Color{166, 219, 226, 100});
    }
}
} // namespace

Game::~Game() {
    renderer_.Shutdown();
    if (audio_ != nullptr) audio_->Shutdown();
}

bool Game::Initialize() {
    player_ = std::make_unique<PlayerKasyan>(Vector3{-8.0F, 0.0F, -3.5F});
    pudzhik_ = std::make_unique<AllyPudzhik>(Vector3{-9.8F, 0.0F, -5.0F});
    tuzlim_ = std::make_unique<AllyTuzlim>(Vector3{-6.1F, 0.0F, -5.2F});
    if (!renderer_.Initialize(GetScreenWidth(), GetScreenHeight(),
                              BABKAROS_ASSET_DIR "/shaders/heat_distortion.frag",
                              BABKAROS_ASSET_DIR "/shaders/village_lighting.vs",
                              BABKAROS_ASSET_DIR "/shaders/village_lighting.fs")) {
        TraceLog(LOG_ERROR, "Failed to initialize the 3D renderer.");
        return false;
    }
    audio_ = &AudioSystem::GetInstance();
    if (audio_->Initialize(BABKAROS_ASSET_DIR)) audio_->PlayMusic("village_bass", 0.38F);
    renderer_.Follow(player_->GetPosition());
    return true;
}

Vector3 Game::GetPlayerPosition() const noexcept {
    return player_ ? player_->GetPosition() : Vector3{0.0F, 0.0F, 0.0F};
}

void Game::StartChaos() {
    phase_ = Phase::Chaos;
    audio_->PlaySound("pickup", 0.9F);
    audio_->PlaySound("omen", 0.75F);
    const Vector3 p = GetPlayerPosition();
    constexpr std::array<Vector3, 7> offsets{{
        Vector3{-8.0F, 0.0F, -3.0F}, Vector3{-5.0F, 0.0F, 5.0F}, Vector3{1.0F, 0.0F, -8.0F},
        Vector3{8.0F, 0.0F, 1.5F}, Vector3{7.0F, 0.0F, 7.0F}, Vector3{-10.0F, 0.0F, 4.0F},
        Vector3{1.0F, 0.0F, 9.0F}
    }};
    omon_.clear();
    for (std::size_t i = 0; i < offsets.size(); ++i) {
        omon_.push_back(std::make_unique<EnemyCharacter>("OMON", Offset(p, offsets[i].x, 0.0F, offsets[i].z)));
    }
}

void Game::StartBossFight() {
    phase_ = Phase::BossFight;
    const Vector3 p = GetPlayerPosition();
    babka_ = std::make_unique<BossBabka>(Offset(p, 8.5F, 0.0F, -4.5F));
    ded_ = std::make_unique<BossDed>(Offset(p, 10.0F, 0.0F, 4.3F));
    audio_->PlaySound("omen", 1.0F);
}

void Game::AttackNearestTarget() {
    if (!player_->IsAttackReady()) return;
    Character* closest = nullptr;
    float closestDistance = player_->GetAttackRange();
    const Vector3 origin = player_->GetPosition();
    const auto consider = [&closest, &closestDistance, origin](Character* candidate) {
        if (candidate == nullptr || !candidate->IsAlive()) return;
        const float distance = DistanceXZ(origin, candidate->GetPosition());
        if (distance < closestDistance) { closestDistance = distance; closest = candidate; }
    };
    for (auto& enemy : omon_) consider(enemy.get());
    if (babka_) consider(babka_.get());
    if (ded_) consider(ded_.get());
    if (closest != nullptr) {
        closest->TakeDamage(player_->GetAttackDamage());
        player_->StartAttack();
        audio_->PlaySound("hit", 0.7F);
    }
}

void Game::UpdateAllies(float dt) {
    const Vector3 playerPosition = GetPlayerPosition();
    pudzhik_->Update(dt, playerPosition);
    tuzlim_->Update(dt, playerPosition);
    std::vector<Character*> targets;
    targets.reserve(omon_.size() + 2U);
    for (auto& enemy : omon_) targets.push_back(enemy.get());
    if (babka_) targets.push_back(babka_.get());
    if (ded_) targets.push_back(ded_.get());

    const auto allyAttack = [&targets](Character& ally, float range, float damage, bool ready, const auto& startAttack) {
        if (!ready) return;
        Character* target = nullptr;
        float nearest = range;
        for (Character* candidate : targets) {
            if (!candidate || !candidate->IsAlive()) continue;
            const float distance = DistanceXZ(ally.GetPosition(), candidate->GetPosition());
            if (distance < nearest) { nearest = distance; target = candidate; }
        }
        if (target) { target->TakeDamage(damage); startAttack(); }
    };
    allyAttack(*pudzhik_, pudzhik_->GetAttackRange(), pudzhik_->GetAttackDamage(),
               pudzhik_->IsAttackReady(), [this]() { pudzhik_->StartAttack(); });
    allyAttack(*tuzlim_, tuzlim_->GetAttackRange(), tuzlim_->GetAttackDamage(),
               tuzlim_->IsAttackReady(), [this]() { tuzlim_->StartAttack(); });
    if (DistanceXZ(tuzlim_->GetPosition(), playerPosition) <= tuzlim_->GetAuraRadius()) {
        player_->SetPanicLevel(player_->GetPanicLevel() - 2.4F * dt);
    }
}

void Game::UpdateCombat(float dt) {
    const Vector3 playerPosition = GetPlayerPosition();
    if (phase_ == Phase::Chaos) {
        for (auto& enemy : omon_) {
            enemy->Update(dt, playerPosition);
            if (enemy->CanAttack() && enemy->DistanceTo(playerPosition) <= enemy->GetAttackRange()) {
                player_->TakeDamage(enemy->GetAttackDamage());
                enemy->StartAttack();
            }
        }
        std::erase_if(omon_, [](const std::unique_ptr<EnemyCharacter>& enemy) { return !enemy->IsAlive(); });
        if (omon_.empty()) StartBossFight();
    }

    if (phase_ == Phase::BossFight && babka_ && ded_) {
        babka_->Update(dt, playerPosition);
        ded_->Update(dt, playerPosition);
        const bool flameActive = babka_->IsFlameActive();
        if (flameActive && babka_->DistanceTo(playerPosition) <= babka_->GetAttackRadius()) {
            player_->TakeDamage(babka_->GetDamagePerSecond() * dt);
            player_->ApplyBurning(2.0F);
        }
        const bool minigunActive = ded_->IsFiring();
        if (minigunActive && ded_->DistanceTo(playerPosition) <= ded_->GetAttackRadius()) {
            player_->TakeDamage(ded_->GetDamagePerSecond() * dt);
        }
        if (flameActive && !lastFlameState_) audio_->playSpatialSound("flamethrower", babka_->GetPosition(), playerPosition);
        if (minigunActive && !lastMinigunState_) audio_->playSpatialSound("minigun", ded_->GetPosition(), playerPosition);
        lastFlameState_ = flameActive;
        lastMinigunState_ = minigunActive;
        if (!babka_->IsAlive() && !ded_->IsAlive()) phase_ = Phase::Victory;
    }
    if (!player_->IsAlive()) phase_ = Phase::Defeat;
}

void Game::Update(float dt) {
    if (finished_) return;
    dt = std::clamp(dt, 0.0F, 0.05F);
    elapsedTime_ += dt;
    interactionHintTimer_ = std::max(0.0F, interactionHintTimer_ - dt);
    audio_->Update();
    if (IsKeyPressed(KEY_ESCAPE)) { finished_ = true; return; }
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
    player_->Update(dt, GetPlayerPosition());
    Vector3 p = GetPlayerPosition();
    p.x = std::clamp(p.x, -worldHalfExtent_, worldHalfExtent_);
    p.z = std::clamp(p.z, -worldHalfExtent_, worldHalfExtent_);
    player_->SetPosition(p);
    renderer_.Follow(p);

    if (phase_ == Phase::Preparation && IsKeyPressed(KEY_E)) {
        if (DistanceXZ(p, Vector3{-11.0F, 0.0F, -7.0F}) <= 2.3F) {
            gnomeStolen_ = true;
            StartChaos();
        } else interactionHintTimer_ = 1.8F;
    }
    if (IsKeyPressed(KEY_F) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) AttackNearestTarget();
    UpdateAllies(dt);
    UpdateCombat(dt);
}

float Game::GetHeatDistortionIntensity() const noexcept {
    if (phase_ == Phase::BossFight && babka_ && babka_->IsFlameActive()) return 0.95F;
    return 0.0F;
}

void Game::DrawVillage() {
    const Vector3 focus = GetPlayerPosition();
    renderer_.GroundPlane(Vector3{0.0F, -0.16F, 0.0F}, Vector2{82.0F, 82.0F}, Color{70, 111, 65, 255});
    // Mottled grass patches and tufts provide scale and break up the broad terrain.
    for (int i = 0; i < 95; ++i) {
        const float x = -30.0F + static_cast<float>((i * 37) % 600) * 0.1F;
        const float z = -30.0F + static_cast<float>((i * 71) % 600) * 0.1F;
        const float radius = 0.23F + static_cast<float>(i % 5) * 0.075F;
        renderer_.Ball(Vector3{x, -0.105F, z}, Vector3{radius, 0.025F, radius * 0.72F},
                       i % 2 == 0 ? Color{81, 124, 68, 255} : Color{61, 101, 57, 255});
    }
    // Packed-earth lane with wheel ruts, stones and weeds.
    renderer_.GroundPlane(Vector3{0.0F, -0.075F, 0.0F}, Vector2{5.6F, 70.0F}, Color{132, 105, 72, 255});
    renderer_.GroundPlane(Vector3{-2.2F, -0.065F, -2.0F}, Vector2{31.0F, 4.7F}, Color{126, 100, 70, 255});
    for (int i = 0; i < 32; ++i) {
        const float x = -15.0F + (i % 8) * 4.1F;
        const float z = -29.0F + (i / 8) * 18.0F;
        renderer_.Ball(Vector3{x, -0.02F, z}, Vector3{0.11F, 0.035F, 0.15F}, Color{154, 143, 112, 255});
        renderer_.Ball(Vector3{x + 0.35F, 0.04F, z + 0.12F}, Vector3{0.055F, 0.18F, 0.05F}, Color{74, 132, 62, 255});
    }
    renderer_.GroundPlane(Vector3{-11.0F, -0.04F, -7.0F}, Vector2{18.0F, 15.0F}, Color{104, 92, 65, 255});
    renderer_.GroundPlane(Vector3{12.8F, -0.035F, 7.0F}, Vector2{18.0F, 14.0F}, Color{107, 102, 78, 255});

    DrawHouse(renderer_, Vector3{-11.0F, 0.0F, -14.0F});
    // A detached woodshed with stacked firewood, tools, feed sacks and a rusted roof.
    renderer_.Box(Vector3{-20.0F, 0.95F, -7.0F}, Vector3{4.5F, 1.8F, 3.8F}, Color{102, 68, 43, 255});
    renderer_.BoxTilted(Vector3{-20.0F, 2.05F, -7.0F}, Vector3{5.0F, 0.2F, 4.2F}, Color{70, 59, 45, 255}, Vector3{1, 0, 0}, 5.0F);
    for (int row = 0; row < 3; ++row) {
        for (int log = 0; log < 5; ++log) {
            const Vector3 c{-21.5F + log * 0.65F, 0.25F + row * 0.28F, -4.5F};
            renderer_.CylinderBetween(Offset(c, -0.26F, 0.0F, 0.0F), Offset(c, 0.26F, 0.0F, 0.0F), 0.12F, 0.12F,
                                      log % 2 == 0 ? Color{110, 68, 39, 255} : Color{135, 84, 48, 255});
        }
    }
    for (float x : {-17.0F, -5.0F}) DrawLantern(renderer_, Vector3{x, 0.0F, -8.5F}, elapsedTime_);
    for (float x = -18.0F; x <= -4.0F; x += 2.0F) {
        renderer_.CylinderBetween(Vector3{x, 0.0F, -2.8F}, Vector3{x, 0.9F, -2.8F}, 0.055F, 0.055F, Color{113, 75, 44, 255});
        renderer_.CylinderBetween(Vector3{x, 0.9F, -2.8F}, Vector3{x, 0.9F, 0.4F}, 0.055F, 0.055F, Color{113, 75, 44, 255});
    }
    // Garden beds, cabbage heads, beets, and a few old buckets around the cottage.
    for (int bed = 0; bed < 4; ++bed) {
        const float z = -21.0F + bed * 1.75F;
        renderer_.Box(Vector3{-3.3F, 0.12F, z}, Vector3{3.4F, 0.23F, 1.2F}, Color{81, 58, 39, 255});
        for (int crop = 0; crop < 7; ++crop) {
            const float x = -4.6F + crop * 0.43F;
            renderer_.Ball(Vector3{x, 0.38F, z + std::sin(static_cast<float>(crop)) * 0.18F}, Vector3{0.22F, 0.22F, 0.22F},
                           crop % 2 == 0 ? Color{63, 129, 55, 255} : Color{151, 72, 60, 255});
            renderer_.Ball(Vector3{x, 0.55F, z}, Vector3{0.11F, 0.045F, 0.10F}, Color{108, 159, 66, 255});
        }
    }
    for (int barrel = 0; barrel < 4; ++barrel) {
        const Vector3 c{-16.0F + barrel * 1.25F, 0.57F, -3.0F};
        renderer_.Cylinder(c, 0.38F, 1.12F, Color{109, 72, 43, 255});
        for (float y : {0.14F, 0.9F}) renderer_.Torus(Offset(c, 0.0F, y, 0.0F), 0.39F, 0.035F, Color{86, 89, 83, 255});
        renderer_.Box(Offset(c, 0.0F, 0.58F, 0.0F), Vector3{0.68F, 0.04F, 0.68F}, Color{119, 78, 45, 255});
    }
    DrawPartySetDressing(renderer_, elapsedTime_);
    // Pool masonry, coping stones, water surface, ladders and submerged tractor.
    const Vector3 pool{13.0F, 0.0F, 7.0F};
    renderer_.Box(Offset(pool, 0.0F, 0.15F, 0.0F), Vector3{13.0F, 0.46F, 10.4F}, Color{166, 160, 139, 255});
    renderer_.Box(Offset(pool, 0.0F, 0.37F, 0.0F), Vector3{12.2F, 0.23F, 9.6F}, Color{52, 112, 145, 255});
    renderer_.GroundPlane(Offset(pool, 0.0F, 0.49F, 0.0F), Vector2{11.7F, 9.1F}, Color{59, 153, 185, 208});
    for (int ripple = 0; ripple < 9; ++ripple) {
        const float x = -4.6F + (ripple % 3) * 4.5F;
        const float z = -3.5F + (ripple / 3) * 3.0F;
        renderer_.Torus(Offset(pool, x, 0.505F, z), 0.52F + 0.10F * std::sin(elapsedTime_ + ripple), 0.018F,
                        Color{190, 235, 232, 120});
    }
    DrawZaporizhets(renderer_, Offset(pool, 0.0F, -0.05F, 0.15F), elapsedTime_);
    for (int rung = 0; rung < 6; ++rung) {
        const float y = 0.49F - rung * 0.17F;
        renderer_.CylinderBetween(Offset(pool, -5.8F, y, -0.9F), Offset(pool, -5.8F, y, 0.9F), 0.035F, 0.035F, Color{197, 195, 176, 255});
    }
    renderer_.CylinderBetween(Offset(pool, -5.8F, 0.49F, -0.9F), Offset(pool, -5.8F, 1.7F, -0.9F), 0.045F, 0.045F, Color{197, 195, 176, 255});
    renderer_.CylinderBetween(Offset(pool, -5.8F, 0.49F, 0.9F), Offset(pool, -5.8F, 1.7F, 0.9F), 0.045F, 0.045F, Color{197, 195, 176, 255});

    // Village environment: orchard trees, stacked hay, fencing, rocks and an old well.
    constexpr std::array<Vector3, 18> trees{{
        Vector3{-28,0,-26},Vector3{-23,0,-26},Vector3{-28,0,-18},Vector3{-25,0,-10},Vector3{-29,0,0},
        Vector3{-27,0,11},Vector3{-23,0,22},Vector3{-17,0,27},Vector3{-7,0,27},Vector3{4,0,27},
        Vector3{24,0,26},Vector3{29,0,19},Vector3{27,0,9},Vector3{29,0,-3},Vector3{25,0,-14},
        Vector3{23,0,-25},Vector3{3,0,-27},Vector3{15,0,-25}
    }};
    for (std::size_t i = 0; i < trees.size(); ++i) DrawTree(renderer_, trees[i], 0.8F + static_cast<float>(i % 4) * 0.09F, elapsedTime_, static_cast<int>(i));
    for (int post = 0; post < 12; ++post) {
        const float x = -25.0F + post * 2.25F;
        renderer_.Cylinder(Vector3{x, 0.63F, 16.0F}, 0.09F, 1.25F, Color{100, 65, 40, 255});
        renderer_.CylinderBetween(Vector3{x, 0.75F, 16.0F}, Vector3{x + 2.25F, 0.75F, 16.0F}, 0.055F, 0.055F, Color{128, 83, 48, 255});
        renderer_.CylinderBetween(Vector3{x, 0.39F, 16.0F}, Vector3{x + 2.25F, 0.39F, 16.0F}, 0.055F, 0.055F, Color{128, 83, 48, 255});
    }
    for (int hay = 0; hay < 4; ++hay) {
        const Vector3 c{19.0F + hay * 1.0F, 0.54F, -12.0F + (hay % 2) * 0.85F};
        renderer_.Ball(c, Vector3{0.75F, 0.55F, 0.65F}, Color{191, 157, 77, 255});
        renderer_.Torus(Offset(c, 0.0F, 0.0F, 0.0F), 0.59F, 0.035F, Color{144, 104, 48, 255});
    }
    // Stone well with timber crank, bucket, rope and scattered cobbles.
    renderer_.Cylinder(Vector3{4.0F, 0.42F, -13.0F}, 1.1F, 0.82F, Color{120, 119, 104, 255});
    renderer_.Cylinder(Vector3{4.0F, 0.86F, -13.0F}, 0.77F, 0.08F, Color{37, 77, 83, 255});
    for (float side : {-1.0F, 1.0F}) renderer_.Cylinder(Vector3{4.0F + side * 0.95F, 1.5F, -13.0F}, 0.09F, 1.5F, Color{93, 59, 37, 255});
    renderer_.CylinderBetween(Vector3{3.05F, 2.15F, -13.0F}, Vector3{4.95F, 2.15F, -13.0F}, 0.09F, 0.09F, Color{94, 59, 37, 255});
    renderer_.Cylinder(Vector3{4.0F, 1.72F, -13.0F}, 0.07F, 0.78F, Color{102, 63, 39, 255});
    renderer_.Box(Vector3{4.0F, 1.33F, -13.0F}, Vector3{0.45F, 0.25F, 0.42F}, Color{127, 89, 52, 255});
    for (int rock = 0; rock < 16; ++rock) {
        const float angle = static_cast<float>(rock) * 0.91F;
        renderer_.Ball(Vector3{4.0F + std::cos(angle) * (1.25F + 0.12F * (rock % 3)), 0.12F,
                               -13.0F + std::sin(angle) * (1.25F + 0.12F * (rock % 3))},
                       Vector3{0.20F, 0.13F, 0.24F}, Color{106, 108, 100, 255});
    }
    // Distant cottage smoke drifts above the roof in soft 3D puffs.
    for (int puff = 0; puff < 6; ++puff) {
        const float phase = elapsedTime_ * 0.28F + puff * 0.55F;
        renderer_.Ball(Vector3{-7.3F + std::sin(phase) * 0.5F, 6.7F + puff * 0.7F, -15.5F},
                       Vector3{0.56F + puff * 0.07F, 0.43F + puff * 0.06F, 0.50F + puff * 0.05F},
                       Color{150, 158, 155, 58});
    }

    // A crowd of many tiny independent 3D revelers creates scale without
    // thousands of costly rigid-body actors. Their running bounce animates.
    if (phase_ == Phase::Chaos || phase_ == Phase::BossFight || phase_ == Phase::Victory) {
        for (int i = 0; i < 116; ++i) {
            float x = -2.5F + static_cast<float>((i * 47) % 260) * 0.1F;
            const float z = -8.0F + static_cast<float>((i * 83) % 190) * 0.1F;
            // Keep the crowd on the deck, not floating over the deep end.
            if (x > 6.5F && x < 19.5F && z > 1.8F && z < 12.2F) x = 21.0F + static_cast<float>((i * 13) % 70) * 0.1F;
            const float bob = std::abs(std::sin(elapsedTime_ * (5.0F + i % 4) + i * 0.7F)) * 0.12F;
            const Color shirts[]{Color{203, 83, 68, 255}, Color{209, 177, 85, 255}, Color{88, 134, 177, 255}, Color{118, 165, 106, 255}};
            renderer_.Box(Vector3{x, 0.76F + bob, z}, Vector3{0.27F, 0.62F, 0.23F}, shirts[i % 4], static_cast<float>(i * 41 % 360));
            renderer_.Ball(Vector3{x, 1.19F + bob, z}, Vector3{0.19F, 0.20F, 0.18F}, Color{217, 174, 135, 255});
            if (i % 7 == 0) renderer_.CylinderBetween(Vector3{x + 0.18F, 0.95F + bob, z}, Vector3{x + 0.36F, 1.40F + bob, z + 0.12F}, 0.035F, 0.035F, Color{185, 149, 81, 255});
        }
    }

    if (!gnomeStolen_ && phase_ == Phase::Preparation) {
        const Vector3 gnome{-11.0F, 0.0F, -7.0F};
        renderer_.Cylinder(Offset(gnome, 0.0F, 0.27F, 0.0F), 0.22F, 0.50F, Color{177, 53, 71, 255});
        renderer_.Ball(Offset(gnome, 0.0F, 0.65F, 0.0F), Vector3{0.19F, 0.18F, 0.18F}, Color{232, 181, 139, 255});
        renderer_.DrawCone(Offset(gnome, 0.0F, 0.76F, 0.0F), Vector3{0.0F, 1.0F, 0.0F}, 0.43F, 0.25F, Color{184, 43, 66, 255});
        renderer_.Ball(Offset(gnome, 0.0F, 1.23F, 0.0F), Vector3{0.04F, 0.05F, 0.04F}, GOLD);
        renderer_.Cylinder(Offset(gnome, 0.0F, 0.06F, 0.0F), 0.25F, 0.10F, Color{86, 64, 42, 255});
    }

    if (player_) player_->Draw(renderer_, elapsedTime_);
    if (pudzhik_) pudzhik_->Draw(renderer_, elapsedTime_);
    if (tuzlim_) tuzlim_->Draw(renderer_, elapsedTime_);
    for (const auto& enemy : omon_) enemy->Draw(renderer_, elapsedTime_);
    if (babka_ && babka_->IsAlive()) babka_->Draw(renderer_, elapsedTime_);
    if (ded_ && ded_->IsAlive()) ded_->Draw(renderer_, elapsedTime_);

    // A nearby sparkle ring marks the interactable objective and remains in
    // world space, so the camera parallax reinforces its position.
    if (!gnomeStolen_ && phase_ == Phase::Preparation) {
        renderer_.Torus(Vector3{-11.0F, 0.035F, -7.0F}, 0.54F + 0.07F * std::sin(elapsedTime_ * 3.0F), 0.025F, GOLD);
    }
    (void)focus;
}

void Game::DrawHud() const {
    DrawRectangleGradientV(0, 0, GetScreenWidth(), 108, Color{10, 15, 20, 228}, Color{10, 15, 20, 0});
    DrawText("PROJECT BABKA: PARTY HARD", 20, 12, 20, Color{255, 229, 175, 255});
    DrawText(PhaseName(static_cast<int>(phase_)), 20, 38, 20, RAYWHITE);
    DrawText("WASD / ARROWS move   SHIFT sprint   F / LEFT CLICK attack   E interact", 20, 70, 16, LIGHTGRAY);
    const int x = 20;
    const int y = 94;
    constexpr int width = 235;
    DrawRectangle(x, y, width, 12, Color{29, 32, 34, 235});
    if (player_) {
        const float health = std::clamp(player_->GetHp() / player_->GetMaxHp(), 0.0F, 1.0F);
        DrawRectangle(x, y, static_cast<int>(width * health), 12, GREEN);
        DrawText(TextFormat("HP %.0f / %.0f", player_->GetHp(), player_->GetMaxHp()), x + width + 10, y - 4, 16, WHITE);
        const int panicX = x + width + 118;
        DrawRectangle(panicX, y, 142, 12, Color{29, 32, 34, 235});
        DrawRectangle(panicX, y, static_cast<int>(142.0F * player_->GetPanicLevel() / 100.0F), 12, ORANGE);
        DrawText(TextFormat("PANIC %.0f%%", player_->GetPanicLevel()), panicX + 150, y - 4, 16, WHITE);
        if (player_->IsBurning()) DrawText("BURNING!", GetScreenWidth() - 150, 25, 20, ORANGE);
    }
    if (phase_ == Phase::Chaos) DrawText(TextFormat("OMON: %d remaining", static_cast<int>(omon_.size())), GetScreenWidth() - 240, 66, 18, SKYBLUE);
    if (phase_ == Phase::BossFight && ded_) DrawText(TextFormat("MINIGUN WIND-UP: %d%%", static_cast<int>(ded_->GetSpinUp() / 1.3F * 100.0F)), GetScreenWidth() - 270, 66, 18, ORANGE);
    if (interactionHintTimer_ > 0.0F) DrawText("Find the red-capped garden gnome beside the cottage.", GetScreenWidth() / 2 - 215, GetScreenHeight() - 42, 18, YELLOW);
    if (phase_ == Phase::Victory || phase_ == Phase::Defeat) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 160});
        const char* message = phase_ == Phase::Victory ? "THE VILLAGE WILL NEVER FORGET" : "THE PARTY IS OVER";
        DrawText(message, GetScreenWidth() / 2 - MeasureText(message, 32) / 2, GetScreenHeight() / 2 - 25, 32, WHITE);
        DrawText("Press ENTER or ESC to exit", GetScreenWidth() / 2 - 120, GetScreenHeight() / 2 + 25, 18, LIGHTGRAY);
    }
}

void Game::Render() {
    renderer_.BeginWorld(Color{135, 184, 207, 255});
    DrawVillage();
    renderer_.EndWorld();
    renderer_.BeginPresentation(GetHeatDistortionIntensity());
    DrawHud();
    renderer_.EndPresentation();
}
