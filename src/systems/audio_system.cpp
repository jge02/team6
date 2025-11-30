#include "audio_system.hpp"
#include <iostream>
#include <algorithm>
#include "common.hpp"


AudioSystem::AudioSystem()
    : current_music(nullptr), current_music_name(""), music_volume(BACKGROUND_MUSIC_VOLUME), sound_volume(EFFECTS_VOLUME) {
}

AudioSystem::~AudioSystem() {
    // Clean up all music tracks
    for (auto& pair : music_tracks) {
        if (pair.second != nullptr) {
            Mix_FreeMusic(pair.second);
        }
    }
    music_tracks.clear();
    current_music = nullptr;

    // Clean up all sound effects
    for (auto& pair : sounds) {
        if (pair.second != nullptr) {
            Mix_FreeChunk(pair.second);
        }
    }
    sounds.clear();
}



bool AudioSystem::load_music(const std::string& name, const std::string& path) {
    Mix_Music* music = Mix_LoadMUS(path.c_str());
    if (music == nullptr) {
        std::cerr << "Failed to load music from " << path << ": " << Mix_GetError() << std::endl;
        return false;
    }
    music_tracks[name] = music;
    std::cout << "Loaded music: " << name << " from " << path << std::endl;
    return true;
}

void AudioSystem::play_music(const std::string& name) {
    auto it = music_tracks.find(name);
    if (it != music_tracks.end() && it->second != nullptr) {
        current_music = it->second;
        current_music_name = name;
        Mix_VolumeMusic(music_volume);
        Mix_PlayMusic(current_music, -1); // -1 = loop indefinitely
        std::cout << "Playing music: " << name << std::endl;
    }
}

void AudioSystem::play_music() {
    if (current_music != nullptr) {
        Mix_VolumeMusic(music_volume);
        Mix_PlayMusic(current_music, -1);
    }
}

void AudioSystem::stop_music() {
    Mix_HaltMusic();
}

void AudioSystem::set_music_volume(int volume) {
    music_volume = volume;
    Mix_VolumeMusic(music_volume);
}

bool AudioSystem::load_sound(const std::string& name, const std::string& path) {
    Mix_Chunk* sound = Mix_LoadWAV(path.c_str());
    if (sound == nullptr) {
        std::cerr << "Failed to load sound from " << path << ": " << Mix_GetError() << std::endl;
        return false;
    }
    sounds[name] = sound;
    return true;
}



void AudioSystem::play_sound(const std::string& name) {
    auto it = sounds.find(name);
    if (it != sounds.end() && it->second != nullptr) {
        Mix_VolumeChunk(it->second, sound_volume);
        Mix_PlayChannel(-1, it->second, 0);
    }
}



void AudioSystem::play_sound(const std::string& name, float volume_multiplier) {
    auto it = sounds.find(name);
    if (it != sounds.end() && it->second != nullptr) {


        int adjusted_volume = static_cast<int>(sound_volume * volume_multiplier);


        Mix_VolumeChunk(it->second, adjusted_volume);
        Mix_PlayChannel(-1, it->second, 0);
    }
}



void AudioSystem::set_sound_volume(int volume) {
    sound_volume = volume;
}

void AudioSystem::switch_music(const std::string& name, int fade_ms) {
    // Don't switch if already playing this track
    if (current_music_name == name) {
        return;
    }

    auto it = music_tracks.find(name);
    if (it != music_tracks.end() && it->second != nullptr) {
        // Quick crossfade: halt current music immediately, then fade in new
        if (Mix_PlayingMusic()) {
            Mix_HaltMusic();  // Stop immediately instead of fade out (no blocking)
        }

        // Set new music
        current_music = it->second;
        current_music_name = name;

        // Fade in new music with shorter time for smoother transition
        Mix_VolumeMusic(music_volume);
        int quick_fade = std::min(fade_ms, 500);  // Max 500ms to avoid stutter
        Mix_FadeInMusic(current_music, -1, quick_fade);
        std::cout << "Switching music to: " << name << std::endl;
    }
}

std::string AudioSystem::get_current_music() const {
    return current_music_name;
}

void AudioSystem::set_slow_motion_mode(bool enabled, float volume_scale) {
    if (enabled && !slow_motion_enabled) {
        // Entering slow motion mode
        slow_motion_enabled = true;
        current_volume_scale = volume_scale;
        original_music_volume = music_volume;
        original_sound_volume = sound_volume;

        // Scale music volume for slow motion
        int new_music_volume = music_volume * volume_scale;
        Mix_VolumeMusic(new_music_volume);

        // Scale all channel volumes
        int new_sound_volume = sound_volume * volume_scale;
        for (int i = 0; i < MIX_CHANNELS; i++) {
            Mix_Volume(i, new_sound_volume);
        }
    }
    else if (!enabled && slow_motion_enabled) {
        // Exiting slow motion mode
        slow_motion_enabled = false;
        current_volume_scale = 1.0f;

        // Restore music volume
        Mix_VolumeMusic(original_music_volume);

        // Restore sound effect volumes
        for (int i = 0; i < MIX_CHANNELS; i++) {
            Mix_Volume(i, original_sound_volume);
        }
    }
}