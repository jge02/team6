#pragma once

#include <SDL_mixer.h>
#include <string>
#include <map>

// System responsible for music & sound management
class AudioSystem {
public:
    AudioSystem();
    ~AudioSystem();
    
    // Music management
    bool load_music(const std::string& name, const std::string& path);
    void play_music();
    void stop_music();
    void set_music_volume(int volume); // 0-128
    
    // Sound effect management
    bool load_sound(const std::string& name, const std::string& path);
    void play_sound(const std::string& name);
    void play_sound(const std::string& name, float volume_multiplier);
    void set_sound_volume(int volume); // 0-128
    
    // Slow motion audio effects
    void set_slow_motion_mode(bool enabled, float volume_scale = 0.6f);
    bool is_slow_motion_mode() const { return slow_motion_enabled; }
    float get_current_volume_scale() const { return current_volume_scale; }
    
private:
    Mix_Music* background_music;
    std::map<std::string, Mix_Chunk*> sounds;
    int music_volume;
    int sound_volume;
    
    // Slow motion state
    bool slow_motion_enabled = false;
    float current_volume_scale = 1.0f;
    int original_music_volume = 0;
    int original_sound_volume = 0;
};
