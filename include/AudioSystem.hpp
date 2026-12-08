#pragma once

#include <raylib.h>

#include <string>
#include <unordered_map>

class AudioSystem final {
public:
    static AudioSystem& GetInstance();

    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;
    ~AudioSystem();

    bool Initialize(const std::string& assetDirectory);
    void Shutdown() noexcept;
    void Update();
    void PlayMusic(const std::string& name, float volume = 0.45F);
    void StopMusic();
    void PlaySound(const std::string& name, float volume = 1.0F);
    void playSpatialSound(const std::string& name, Vector2 sourcePos, Vector2 listenerPos);
    [[nodiscard]] bool IsReady() const noexcept { return audioReady_; }

private:
    AudioSystem() = default;

    std::unordered_map<std::string, Sound> sounds_;
    std::unordered_map<std::string, Music> music_;
    std::string activeMusic_;
    bool audioReady_ = false;

    void LoadSoundIfPresent(const std::string& name, const std::string& path);
    void LoadMusicIfPresent(const std::string& name, const std::string& path);
};
