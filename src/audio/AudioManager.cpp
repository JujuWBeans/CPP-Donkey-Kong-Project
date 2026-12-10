#include "audio/AudioManager.hpp"

#include <allegro5/allegro.h>
#include <allegro5/allegro_acodec.h>
#include <allegro5/allegro_audio.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string_view>

namespace {
template<class T, void (*Destroy)(T*)>
struct DestroyWithAllegro {
    void operator()(T* value) const { Destroy(value); }
};
template<class T, void (*Destroy)(T*)>
using Handle = std::unique_ptr<T, DestroyWithAllegro<T, Destroy>>;

using Sample = Handle<ALLEGRO_SAMPLE, al_destroy_sample>;
using Instance = Handle<ALLEGRO_SAMPLE_INSTANCE, al_destroy_sample_instance>;

struct AudioInstallation {
    bool owned = false;
    ~AudioInstallation() {
        if (owned) al_uninstall_audio();
    }
};

template<class Enum>
constexpr std::size_t index(Enum value) { return static_cast<std::size_t>(value); }

constexpr std::array<const char*, index(SoundEffect::Count)> effectPaths{
    "sfx/mario/step.wav", "sfx/mario/jump.wav", "sfx/kong/thud.wav",
    "sfx/hazards/barrel_release.wav", "sfx/hazards/special_release.wav",
    "sfx/hazards/oil_feed.wav", "sfx/hazards/ignition.wav", "sfx/hazards/fireball.wav",
    "sfx/items/hammer_pickup.wav", "sfx/hazards/smash.wav", "sfx/items/collectible.wav",
    "sfx/items/rivet.wav", "sfx/hazards/spring_impact.wav", "sfx/items/clearance.wav",
    "sfx/kong/collapse.wav", "sfx/kong/fall.wav",
    "sfx/kong/impact.wav"
};
constexpr std::array<const char*, index(Music::Count)> musicPaths{
    nullptr, "music/stages/girders.wav", "music/stages/conveyor.wav", "music/stages/elevator.wav",
    "music/stages/rivets.wav", "music/stages/bonus.wav", "music/hammer/hammer.wav",
    "music/sequences/opening.wav", "music/sequences/introduction.wav",
    "music/sequences/death.wav", "music/sequences/stage_clear.wav", "music/sequences/reunion.wav"
};

std::string audioDirectory(const std::string& overridePath) {
    if (!overridePath.empty()) return overridePath;
    const Handle<ALLEGRO_PATH, al_destroy_path> path(al_get_standard_path(ALLEGRO_RESOURCES_PATH));
    if (!path) return {};
    al_append_path_component(path.get(), "assets");
    al_append_path_component(path.get(), "audio");
    return al_path_cstr(path.get(), '/');
}

bool installAudio() {
#ifdef _WIN32
    auto* config = al_get_system_config();
    const char* configuredDriver = al_get_config_value(config, "audio", "driver");
    const bool hadConfiguredDriver = configuredDriver != nullptr;
    if (!configuredDriver || std::string_view(configuredDriver) == "default") {
        // The UCRT64 OpenAL backend advances the mixer on hosts where DirectSound stalls.
        al_set_config_value(config, "audio", "driver", "openal");
        const bool installed = al_install_audio();
        if (hadConfiguredDriver) al_set_config_value(config, "audio", "driver", "default");
        else al_remove_config_key(config, "audio", "driver");
        if (installed) return true;
    }
#endif
    return al_install_audio();
}
}

struct AudioManager::Impl {
    struct EffectSlot {
        Instance instance;
        int priority = 0;
        std::uint64_t order = 0;
    };

    // Reverse destruction order keeps the mixer, voice and addon alive while instances detach.
    AudioInstallation installation;
    Handle<ALLEGRO_VOICE, al_destroy_voice> voice;
    Handle<ALLEGRO_MIXER, al_destroy_mixer> mixer;
    std::array<Sample, effectPaths.size()> effects;
    std::array<Sample, musicPaths.size()> tracks;
    Instance music;
    std::vector<EffectSlot> slots;
    std::array<float, index(VolumeBus::Count)> volumes{0.8f, 0.8f, 0.9f};
    std::array<bool, index(VolumeBus::Count)> mutes{};
    std::uint64_t order = 0;
    Music selected = Music::Silent;
    bool ready = false;
    bool warned = false;
    bool paused = false;

    void init(const AudioConfig& config);
    void applyGain();
    bool check(bool success, const char* operation);
};

void AudioManager::Impl::init(const AudioConfig& config) {
    if (!config.enabled) return;
    if (!al_is_system_installed()) {
        check(false, "initialize without the Allegro system");
        return;
    }
    if (!al_is_audio_installed()) {
        installation.owned = installAudio();
        if (!check(installation.owned, "install the audio driver")) return;
    }
    if (!check(al_init_acodec_addon(), "initialize audio codecs")) return;

    voice.reset(al_create_voice(44100, ALLEGRO_AUDIO_DEPTH_INT16, ALLEGRO_CHANNEL_CONF_2));
    if (!check(static_cast<bool>(voice), "open an output device")) return;
    mixer.reset(al_create_mixer(al_get_voice_frequency(voice.get()), ALLEGRO_AUDIO_DEPTH_FLOAT32,
                               al_get_voice_channels(voice.get())));
    if (!check(mixer && al_attach_mixer_to_voice(mixer.get(), voice.get()), "attach the audio mixer")) return;
    music.reset(al_create_sample_instance(nullptr));
    if (!check(music && al_attach_sample_instance_to_mixer(music.get(), mixer.get()), "create the music instance")) return;
    slots.resize(std::clamp(config.effectVoices, std::size_t{1}, std::size_t{16}));
    for (auto& slot : slots) {
        slot.instance.reset(al_create_sample_instance(nullptr));
        if (!check(slot.instance && al_attach_sample_instance_to_mixer(slot.instance.get(), mixer.get()),
                   "create the effects pool")) return;
    }

    const auto directory = audioDirectory(config.assetDirectory);
    if (!check(!directory.empty(), "locate the runtime resources")) return;
    const auto load = [&directory](auto& samples, const auto& paths) {
        for (std::size_t i = 0; i < paths.size(); ++i) {
            if (!paths[i]) continue;
            const auto path = directory + "/" + paths[i];
            samples[i].reset(al_load_sample(path.c_str()));
            if (!samples[i]) std::fprintf(stderr, "Audio: unavailable sample %s\n", path.c_str());
        }
    };
    load(effects, effectPaths);
    load(tracks, musicPaths);
    ready = true;
    applyGain();
}

bool AudioManager::Impl::check(bool success, const char* operation) {
    if (!success && !warned) {
        std::fprintf(stderr, "Audio: could not %s. Gameplay will continue.\n", operation);
        warned = true;
    }
    return success;
}

void AudioManager::Impl::applyGain() {
    if (!ready) return;
    const auto gain = [&](VolumeBus bus) { return mutes[index(bus)] ? 0.0f : volumes[index(bus)]; };
    check(al_set_mixer_gain(mixer.get(), gain(VolumeBus::Master)), "change master volume");
    check(al_set_sample_instance_gain(music.get(), gain(VolumeBus::Music)), "change music volume");
    // Keep headroom even with a full pool and every user volume at 100%.
    const float effectsGain = gain(VolumeBus::Effects) * std::min(0.85f, 2.35f / slots.size());
    for (const auto& slot : slots) {
        check(al_set_sample_instance_gain(slot.instance.get(), effectsGain), "change effects volume");
    }
}

AudioManager::AudioManager(AudioConfig config) : impl_(std::make_unique<Impl>()) {
    impl_->init(config);
    if (config.enabled && !impl_->ready) {
        // Destroy partial handles immediately. The replacement keeps silent controls available.
        impl_ = std::make_unique<Impl>();
    }
}
AudioManager::~AudioManager() = default;
bool AudioManager::available() const { return impl_->ready; }
bool AudioManager::hasSample(SoundEffect effect) const {
    return index(effect) < effectPaths.size() && static_cast<bool>(impl_->effects[index(effect)]);
}
bool AudioManager::hasSample(Music music) const {
    return index(music) < musicPaths.size() && static_cast<bool>(impl_->tracks[index(music)]);
}

void AudioManager::setVolume(VolumeBus bus, float volume) {
    if (index(bus) >= index(VolumeBus::Count)) return;
    impl_->volumes[index(bus)] = std::isfinite(volume) ? std::clamp(volume, 0.0f, 1.0f) : 0.0f;
    impl_->applyGain();
}
float AudioManager::volume(VolumeBus bus) const {
    return index(bus) < index(VolumeBus::Count) ? impl_->volumes[index(bus)] : 0.0f;
}
void AudioManager::setMuted(VolumeBus bus, bool muted) {
    if (index(bus) >= index(VolumeBus::Count)) return;
    impl_->mutes[index(bus)] = muted;
    impl_->applyGain();
}
bool AudioManager::muted(VolumeBus bus) const {
    return index(bus) < index(VolumeBus::Count) && impl_->mutes[index(bus)];
}

void AudioManager::play(SoundEffect effect) {
    auto& state = *impl_;
    if (!state.ready || state.paused || !hasSample(effect)) return;
    auto slot = std::find_if(state.slots.begin(), state.slots.end(), [](const auto& candidate) {
        return !al_get_sample_instance_playing(candidate.instance.get());
    });
    const int priority = soundPriority(effect);
    if (slot == state.slots.end()) {
        slot = std::min_element(state.slots.begin(), state.slots.end(), [](const auto& a, const auto& b) {
            return a.priority != b.priority ? a.priority < b.priority : a.order < b.order;
        });
        if (slot->priority > priority || (slot->priority == priority && priority < 3)) return;
    }
    auto* instance = slot->instance.get();
    if (state.check(al_stop_sample_instance(instance) &&
                    al_set_sample(instance, state.effects[index(effect)].get()) &&
                    al_set_sample_instance_position(instance, 0) &&
                    al_play_sample_instance(instance), "play an effect")) {
        slot->priority = priority;
        slot->order = ++state.order;
    }
}

void AudioManager::selectMusic(Music music) {
    auto& state = *impl_;
    if (!state.ready || music == state.selected) return;
    state.selected = music;
    auto* instance = state.music.get();
    if (!state.check(al_stop_sample_instance(instance), "stop music") || !hasSample(music)) return;
    state.check(al_set_sample(instance, state.tracks[index(music)].get()) &&
                al_set_sample_instance_playmode(instance, loops(music) ? ALLEGRO_PLAYMODE_LOOP : ALLEGRO_PLAYMODE_ONCE) &&
                al_set_sample_instance_position(instance, 0) && al_play_sample_instance(instance), "play music");
}

void AudioManager::clearEffects() {
    if (!impl_->ready) return;
    for (const auto& slot : impl_->slots) {
        if (al_get_sample_instance_playing(slot.instance.get())) {
            impl_->check(al_stop_sample_instance(slot.instance.get()), "stop an effect");
        }
    }
}

void AudioManager::setPaused(bool paused) {
    impl_->paused = paused;
    if (impl_->ready) {
        impl_->check(al_set_mixer_playing(impl_->mixer.get(), !paused), "change mixer pause state");
    }
}
