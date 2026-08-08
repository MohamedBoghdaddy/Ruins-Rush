#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio/miniaudio.h>

#include "AudioEngine.h"
#include <iostream>

AudioEngine& AudioEngine::Instance() {
    static AudioEngine instance;
    return instance;
}

bool AudioEngine::Initialize() {
    if (initialized) return true;

    engine = new ma_engine();
    ma_result result = ma_engine_init(nullptr, engine);
    if (result != MA_SUCCESS) {
        std::cerr << "[AudioEngine] Failed to initialize miniaudio engine, result=" << result << std::endl;
        delete engine;
        engine = nullptr;
        return false;
    }

    initialized = true;
    // Master volume trim — full-scale mix of music + SFX was too loud.
    ma_engine_set_volume(engine, 0.35f);
    std::cout << "[AudioEngine] Initialized (listener volume=" << ma_engine_get_volume(engine) << ")" << std::endl;
    return true;
}

void AudioEngine::Shutdown() {
    if (!initialized) return;

    if (musicSound) {
        ma_sound_uninit(musicSound);
        delete musicSound;
        musicSound = nullptr;
    }

    ma_engine_uninit(engine);
    delete engine;
    engine = nullptr;
    initialized = false;
}

AudioEngine::~AudioEngine() {
    Shutdown();
}

void AudioEngine::PlaySFX(const std::string& path, float volume) {
    if (!initialized) {
        std::cerr << "[AudioEngine] PlaySFX(" << path << ") called before Initialize()" << std::endl;
        return;
    }

    ma_result result = ma_engine_play_sound(engine, path.c_str(), nullptr);
    if (result != MA_SUCCESS) {
        std::cerr << "[AudioEngine] PlaySFX FAILED: " << path << " (ma_result=" << result << ")" << std::endl;
    }
    (void)volume;
}

void AudioEngine::PlayMusic(const std::string& path, float volume) {
    if (!initialized) {
        std::cerr << "[AudioEngine] PlayMusic(" << path << ") called before Initialize()" << std::endl;
        return;
    }

    StopMusic();

    musicSound = new ma_sound();
    ma_result result = ma_sound_init_from_file(engine, path.c_str(),
                                                MA_SOUND_FLAG_STREAM, nullptr, nullptr, musicSound);
    if (result != MA_SUCCESS) {
        std::cerr << "[AudioEngine] Failed to load music: " << path << " (ma_result=" << result << ")" << std::endl;
        delete musicSound;
        musicSound = nullptr;
        return;
    }

    ma_sound_set_looping(musicSound, MA_TRUE);
    ma_sound_set_volume(musicSound, volume);
    ma_result startResult = ma_sound_start(musicSound);
    if (startResult != MA_SUCCESS) {
        std::cerr << "[AudioEngine] Failed to start music: " << path << " (ma_result=" << startResult << ")" << std::endl;
    } else {
        std::cout << "[AudioEngine] Playing music: " << path << std::endl;
    }
}

void AudioEngine::StopMusic() {
    if (musicSound) {
        ma_sound_uninit(musicSound);
        delete musicSound;
        musicSound = nullptr;
    }
}
