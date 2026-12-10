#pragma once

#include "audio/AudioDirector.hpp"

#include <memory>
#include <string>

enum class VolumeBus { Master, Music, Effects, Count };

struct AudioConfig {
    std::size_t effectVoices = 6;
    bool enabled = true;
    std::string assetDirectory;  // Empty uses the resources directory beside the executable.
};

class AudioManager final : public AudioOutput {
public:
    // Create after al_init() and destroy before al_uninstall_system().
    explicit AudioManager(AudioConfig config = {});
    ~AudioManager() override;
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    bool available() const;
    bool hasSample(SoundEffect effect) const;
    bool hasSample(Music music) const;
    void setVolume(VolumeBus bus, float volume);
    float volume(VolumeBus bus) const;
    void setMuted(VolumeBus bus, bool muted);
    bool muted(VolumeBus bus) const;

    void play(SoundEffect effect) override;
    void selectMusic(Music music) override;
    void clearEffects() override;
    void setPaused(bool paused) override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
