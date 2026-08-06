#pragma once

#include <string>
#include <unordered_map>
#include <memory>

// Forward-declare to avoid pulling the huge miniaudio header into every
// translation unit that just wants to play a sound.
struct ma_engine;
struct ma_sound;

class AudioEngine {
public:
    static AudioEngine& Instance();

    bool Initialize();
    void Shutdown();

    // Fire-and-forget one-shot SFX (coin pickup, jump, hit, etc).
    void PlaySFX(const std::string& path, float volume = 1.0f);

    // Looping background music; starting a new track stops the previous one.
    void PlayMusic(const std::string& path, float volume = 0.6f);
    void StopMusic();

private:
    AudioEngine() = default;
    ~AudioEngine();
    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    ma_engine* engine = nullptr;
    ma_sound* musicSound = nullptr;
    bool initialized = false;
};
