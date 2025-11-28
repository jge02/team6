#include "audio_system.hpp"
#include <iostream>
#include "common.hpp"


AudioSystem::AudioSystem() 
    : background_music(nullptr), music_volume(BACKGROUND_MUSIC_VOLUME), sound_volume(EFFECTS_VOLUME) {
}

AudioSystem::~AudioSystem() {
    // Clean up music
    if (background_music != nullptr) {
        Mix_FreeMusic(background_music);
        background_music = nullptr;
    }
    
    // Clean up all sound effects
    for (auto& pair : sounds) {
        if (pair.second != nullptr) {
            Mix_FreeChunk(pair.second);
        }
    }
    sounds.clear();
}

bool AudioSystem::load_music(const std::string& name, const std::string& path) {
    background_music = Mix_LoadMUS(path.c_str());
    if (background_music == nullptr) {
        std::cerr << "Failed to load music from " << path << ": " << Mix_GetError() << std::endl;
        return false;
    }
    return true;
}

void AudioSystem::play_music() {
    if (background_music != nullptr) {
        Mix_VolumeMusic(music_volume);
        Mix_PlayMusic(background_music, -1); // -1 = loop indefinitely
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
