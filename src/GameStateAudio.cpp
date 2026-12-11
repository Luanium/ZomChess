#include "GameState.h"
#include "RaylibAudioManagerReal.h"
#include "EmbeddedAssets.h"
#include <algorithm>

// ── GameState audio method implementations for Raylib build ──────────────────
// (GameState.cpp only defines these under #ifndef RAYLIB_BUILD, using the
// SFML-based AudioManager. Raylib uses RaylibAudioManagerReal.h's AudioManager,
// so we provide equivalent implementations here.)
void GameState::initAudio() {
    AudioManager& audio = AudioManager::getInstance();
    audio.loadMusicFromMemory("menu",    menu_theme_ogg,    menu_theme_ogg_len);
    audio.loadMusicFromMemory("battle",  battle_theme_ogg,  battle_theme_ogg_len);
    audio.loadMusicFromMemory("victory", victory_theme_ogg, victory_theme_ogg_len);
    audio.loadMusicFromMemory("defeat",  defeat_theme_ogg,  defeat_theme_ogg_len);
    audio.setMusicVolume(music_volume);
}

void GameState::playBackgroundMusic(const std::string& track) {
    if (!music_enabled) { AudioManager::getInstance().stopMusic(); return; }
    AudioManager::getInstance().playMusic(track, true);
}

void GameState::stopBackgroundMusic() {
    AudioManager::getInstance().stopMusic();
}

void GameState::setMusicVolume(float volume) {
    music_volume = std::max(0.0f, std::min(100.0f, volume));
    AudioManager::getInstance().setMusicVolume(music_volume);
}

void GameState::setSfxEnabled(bool enabled) {
    sfx_enabled = enabled;
    AudioManager::getInstance().setSoundVolume(enabled ? 70.0f : 0.0f);
}
