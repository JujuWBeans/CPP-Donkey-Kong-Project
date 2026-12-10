#include "audio/AudioManager.hpp"

#include <allegro5/allegro.h>

#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void verifySilentFallback() {
    AudioManager withoutSystem;
    check(!withoutSystem.available(), "audio manager should tolerate an unavailable Allegro system");
    AudioManager disabled({6, false, {}});
    check(!disabled.available() && !disabled.hasSample(SoundEffect::Step), "disabled backend stays silent");
    disabled.setVolume(VolumeBus::Master, 4);
    disabled.setVolume(VolumeBus::Music, -1);
    disabled.setVolume(VolumeBus::Effects, std::numeric_limits<float>::quiet_NaN());
    check(disabled.volume(VolumeBus::Master) == 1 && disabled.volume(VolumeBus::Music) == 0 &&
          disabled.volume(VolumeBus::Effects) == 0, "volumes clamp safely");
    disabled.setMuted(VolumeBus::Master, true);
    check(disabled.muted(VolumeBus::Master) && !disabled.muted(VolumeBus::Music) &&
          disabled.volume(VolumeBus::Master) == 1, "mute is independent of volume and other buses");
    disabled.setMuted(VolumeBus::Master, false);
    disabled.setPaused(true);
    disabled.selectMusic(Music::Hammer);
    disabled.play(SoundEffect::Smash);
    disabled.clearEffects();
    disabled.setPaused(false);
}

void verifyDevice(const char* overridePath) {
    check(al_init(), "initialize Allegro for playback smoke test");
    struct SystemCleanup {
        ~SystemCleanup() { al_uninstall_system(); }
    } system;
    AudioManager audio({2, true, overridePath ? overridePath : ""});
    check(audio.available(), "no usable audio output device");
    for (int i = 0; i < static_cast<int>(SoundEffect::Count); ++i) {
        const auto effect = static_cast<SoundEffect>(i);
        const bool expected = !overridePath || effect != SoundEffect::Jump;
        check(audio.hasSample(effect) == expected, "unexpected effect asset availability");
    }
    for (int i = 1; i < static_cast<int>(Music::Count); ++i) {
        const auto music = static_cast<Music>(i);
        const bool expected = !overridePath || music != Music::Girders;
        check(audio.hasSample(music) == expected, "unexpected music asset availability");
    }
    audio.selectMusic(Music::Girders);
    audio.play(SoundEffect::Jump);
    audio.play(SoundEffect::SpringImpact);
    audio.play(SoundEffect::Smash);
    audio.selectMusic(Music::Hammer);
    al_rest(0.20);
    audio.setPaused(true);
    al_rest(0.10);
    audio.setMuted(VolumeBus::Music, true);
    audio.setPaused(false);
    audio.setMuted(VolumeBus::Music, false);
    audio.selectMusic(Music::Death);
    al_rest(0.20);
    audio.clearEffects();
    audio.selectMusic(Music::Silent);
}
}

int main(int argc, char** argv) {
    try {
        if (argc > 1 && std::string_view(argv[1]) == "--device") {
            verifyDevice(argc > 2 ? argv[2] : nullptr);
        } else {
            verifySilentFallback();
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
