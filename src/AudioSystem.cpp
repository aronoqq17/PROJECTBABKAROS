#include "AudioSystem.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <utility>

AudioSystem& AudioSystem::GetInstance() {
    static AudioSystem instance;
    return instance;
}

AudioSystem::~AudioSystem() {
    Shutdown();
}

bool AudioSystem::Initialize(const std::string& assetDirectory) {
    if (audioReady_) return true;
    if (!IsAudioDeviceReady()) InitAudioDevice();
    audioReady_ = IsAudioDeviceReady();
    if (!audioReady_) return false;

    const std::filesystem::path audioPath = std::filesystem::path(assetDirectory) / "audio";
    LoadSoundIfPresent("flamethrower", (audioPath / "flamethrower.wav").string());
    LoadSoundIfPresent("minigun", (audioPath / "minigun.wav").string());
    LoadSoundIfPresent("hit", (audioPath / "hit.wav").string());
    LoadSoundIfPresent("pickup", (audioPath / "pickup.wav").string());
    LoadSoundIfPresent("omen", (audioPath / "omen.wav").string());
    LoadMusicIfPresent("village_bass", (audioPath / "village_bass.ogg").string());
    return true;
}

void AudioSystem::LoadSoundIfPresent(const std::string& name, const std::string& path) {
    if (!audioReady_ || !std::filesystem::exists(path)) return;
    Sound sound = LoadSound(path.c_str());
    if (IsSoundValid(sound)) sounds_.insert_or_assign(name, sound);
}

void AudioSystem::LoadMusicIfPresent(const std::string& name, const std::string& path) {
    if (!audioReady_ || !std::filesystem::exists(path)) return;
    Music stream = LoadMusicStream(path.c_str());
    if (IsMusicValid(stream)) music_.insert_or_assign(name, stream);
}

void AudioSystem::Shutdown() noexcept {
    if (!audioReady_) return;
    if (!activeMusic_.empty()) StopMusic();
    for (auto& [name, sound] : sounds_) {
        (void)name;
        if (IsSoundValid(sound)) UnloadSound(sound);
    }
    for (auto& [name, stream] : music_) {
        (void)name;
        if (IsMusicValid(stream)) UnloadMusicStream(stream);
    }
    sounds_.clear();
    music_.clear();
    activeMusic_.clear();
    CloseAudioDevice();
    audioReady_ = false;
}

void AudioSystem::Update() {
    if (!audioReady_) return;
    if (!activeMusic_.empty()) {
        const auto found = music_.find(activeMusic_);
        if (found != music_.end()) UpdateMusicStream(found->second);
    }
}

void AudioSystem::PlayMusic(const std::string& name, float volume) {
    if (!audioReady_) return;
    const auto found = music_.find(name);
    if (found == music_.end()) return;
    if (!activeMusic_.empty() && activeMusic_ != name) StopMusic();
    activeMusic_ = name;
    SetMusicVolume(found->second, std::clamp(volume, 0.0F, 1.0F));
    if (!IsMusicStreamPlaying(found->second)) PlayMusicStream(found->second);
}

void AudioSystem::StopMusic() {
    if (!audioReady_ || activeMusic_.empty()) return;
    const auto found = music_.find(activeMusic_);
    if (found != music_.end() && IsMusicStreamPlaying(found->second)) StopMusicStream(found->second);
    activeMusic_.clear();
}

void AudioSystem::PlaySound(const std::string& name, float volume) {
    if (!audioReady_) return;
    const auto found = sounds_.find(name);
    if (found == sounds_.end()) return;
    SetSoundVolume(found->second, std::clamp(volume, 0.0F, 1.0F));
    SetSoundPan(found->second, 0.5F);
    ::PlaySound(found->second);
}

void AudioSystem::playSpatialSound(const std::string& name, Vector2 sourcePos, Vector2 listenerPos) {
    if (!audioReady_) return;
    const auto found = sounds_.find(name);
    if (found == sounds_.end()) return;

    constexpr float maximumAudibleDistance = 900.0F;
    const float dx = sourcePos.x - listenerPos.x;
    const float dy = sourcePos.y - listenerPos.y;
    const float distance = std::sqrt(dx * dx + dy * dy);
    const float attenuation = std::clamp(1.0F - distance / maximumAudibleDistance, 0.0F, 1.0F);
    const float pan = std::clamp(0.5F + (dx / maximumAudibleDistance) * 0.5F, 0.0F, 1.0F);
    if (attenuation <= 0.015F) return;

    SetSoundVolume(found->second, attenuation);
    SetSoundPan(found->second, pan);
    ::PlaySound(found->second);
}
