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
    
private:
    Mix_Music* background_music;
    std::map<std::string, Mix_Chunk*> sounds;
    int music_volume;
    int sound_volume;
};
