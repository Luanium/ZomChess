#pragma once

#include "raylib.h"
#include <cstddef>
#include <string>
#include <unordered_map>

// Raylib audio adapter: owns the active music stream and lazily caches SFX.
class AudioManager final {
public:
    static AudioManager& getInstance();
    bool loadMusicFromMemory(const std::string& name, const void* data, std::size_t size);
    void playMusic(const std::string& name, bool loop = true);
    void stopMusic();
    void setMusicVolume(float volume);
    void updateMusic();
    void updateZombieAmbience(bool active);
    bool loadSoundFromMemory(const std::string&, const void*, std::size_t) { return true; }
    bool loadSoundFromBuffer(const std::string&, int) { return true; }
    void playSound(const std::string& name);
    void setSoundVolume(float volume);
    void shutdown();
    ~AudioManager();

private:
    AudioManager() = default;
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;
    bool ensureInit();

    struct MusicSource { const unsigned char* bytes; int size; };
    bool initialized = false;
    bool currentlyPlaying = false;
    float zombieAmbienceDelay = 0.f;
    float soundVolume = 70.0f;
    float musicVolume = 50.0f;
    std::string currentTrack;
    Music activeMusic{};
    std::unordered_map<std::string, Sound> sounds;
    std::unordered_map<std::string, MusicSource> musicSources;
};
