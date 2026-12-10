#include "audio/AudioDirector.hpp"

#include "gameplay/MotionFrames.hpp"
#include "gameplay/StageGameplay.hpp"

#include <algorithm>
#include <tuple>

int soundPriority(SoundEffect effect) {
    switch (effect) {
    case SoundEffect::Smash:
    case SoundEffect::Collapse:
    case SoundEffect::KongFall:
    case SoundEffect::KongImpact: return 3;
    case SoundEffect::Jump:
    case SoundEffect::HammerPickup:
    case SoundEffect::Collectible:
    case SoundEffect::Rivet: return 2;
    case SoundEffect::Step:
    case SoundEffect::SpringImpact: return 0;
    default: return 1;
    }
}

bool loops(Music music) {
    return music >= Music::Girders && music <= Music::Hammer;
}

AudioFrame AudioFrame::observe(const StageGameplay& stage) {
    const auto& player = stage.player();
    const auto& sequence = stage.objectives().sequence();
    AudioFrame frame;
    frame.grounded = player.grounded();
    frame.jumping = player.state() == PlayerState::Jumping;
    frame.walking = player.state() == PlayerState::Walking && player.walkingVelocity() != 0.0;
    frame.climbing = player.state() == PlayerState::Climbing;
    frame.hammer = stage.combat().hammer().active();
    frame.dead = player.deathCause() != DeathCause::None;
    frame.motionTime = player.animationTime();
    const StageKong* kong = nullptr;
    if (stage.conveyors().kong()) kong = &*stage.conveyors().kong();
    if (stage.elevators().kong()) kong = &*stage.elevators().kong();
    if (stage.rivets().kong()) kong = &*stage.rivets().kong();
    if (kong && kong->beating) frame.kongFist = kong->alternateFist;
    if (const auto& cue = sequence.cue()) {
        frame.sequence = cue->kind;
        frame.defeatPhase = sequence.defeatPhase();
        frame.rescueSignal = sequence.rescueSignal();
        if (cue->travel && !sequence.completed()) {
            frame.departurePose = motion_frames::kongTravel(sequence.elapsed());
        }
    }
    return frame;
}

void AudioDirector::play(SoundEffect effect, double cooldown) {
    auto& next = nextCue_[static_cast<std::size_t>(effect)];
    if (elapsed_ >= next) {
        output_.play(effect);
        next = elapsed_ + cooldown;
    }
}

void AudioDirector::setMusic(Music music) {
    if (music_ != music) {
        music_ = music;
        output_.selectMusic(music);
    }
}

void AudioDirector::clear() {
    output_.clearEffects();
    setMusic(Music::Silent);
    lastTick_.reset();
    nextCue_.fill(0.0);
    elapsed_ = 0.0;
    bonusWarning_ = false;
}

void AudioDirector::beginStage(Music stageMusic, AudioFrame initial) {
    clear();
    stageMusic_ = stageMusic;
    previous_ = initial;
    active_ = true;
    setMusic(stageMusic_);
}

void AudioDirector::showScreen(AudioScreen screen) {
    active_ = false;
    const auto music = screen == AudioScreen::Opening ? Music::Opening :
                       screen == AudioScreen::Introduction ? Music::Introduction : Music::Silent;
    clear();
    setMusic(music);
}

void AudioDirector::playOpeningEffect(SoundEffect effect) {
    if (!paused_ && music_ == Music::Opening) output_.play(effect);
}

void AudioDirector::setBonusWarning(bool active) {
    bonusWarning_ = active;
}

void AudioDirector::setPaused(bool paused) {
    if (paused_ != paused) {
        paused_ = paused;
        output_.setPaused(paused);
    }
}

void AudioDirector::consume(std::uint64_t tick, double seconds, AudioFrame frame,
                            const std::vector<GameplayEvent>& events) {
    if (!active_ || paused_ || (lastTick_ && tick <= *lastTick_)) return;
    lastTick_ = tick;
    elapsed_ += seconds;

    if (frame.dead) {
        if (!previous_.dead) {
            output_.clearEffects();
            setMusic(Music::Death);
        }
    } else if (frame.sequence) {
        if (!previous_.sequence) {
            output_.clearEffects();
            for (const auto& event : events) {
                if (event.type == GameplayEventType::RivetRemoved) {
                    play(SoundEffect::Rivet);
                    break;
                }
            }
            if (*frame.sequence == CharacterSequenceKind::KongDefeat) {
                setMusic(Music::Silent);
            } else {
                setMusic(*frame.sequence == CharacterSequenceKind::FinalRescue ? Music::Reunion : Music::StageClear);
            }
        }
        if (frame.defeatPhase != previous_.defeatPhase && frame.defeatPhase) {
            switch (*frame.defeatPhase) {
            case KongDefeatPhase::Hold: break;
            case KongDefeatPhase::Falling:
                play(SoundEffect::Collapse);
                play(SoundEffect::KongFall);
                break;
            case KongDefeatPhase::Defeated: play(SoundEffect::KongImpact); break;
            case KongDefeatPhase::Reunion:
                output_.clearEffects();
                setMusic(Music::Reunion);
                break;
            }
        }
        if (frame.departurePose && frame.departurePose != previous_.departurePose &&
            *frame.departurePose % 2 == 1) {
            play(SoundEffect::KongThud);
        }
        if (frame.rescueSignal && frame.rescueSignal != previous_.rescueSignal) {
            play(*frame.rescueSignal == RescueSignal::Joined ? SoundEffect::Clearance : SoundEffect::KongThud);
        }
    } else {
        setMusic(frame.hammer ? Music::Hammer : bonusWarning_ ? Music::Bonus : stageMusic_);
        if (previous_.grounded && frame.jumping) play(SoundEffect::Jump);
        if (frame.walking) {
            const int phase = motion_frames::walk(frame.motionTime);
            if (phase % 2 == 0 && (!previous_.walking || phase != motion_frames::walk(previous_.motionTime))) {
                play(SoundEffect::Step);
            }
        } else if (frame.climbing && !frame.hammer && frame.motionTime > 0.0) {
            const int phase = motion_frames::climb(frame.motionTime);
            if (!previous_.climbing || previous_.motionTime == 0.0 ||
                phase != motion_frames::climb(previous_.motionTime)) {
                play(SoundEffect::Step);
            }
        }
        if (frame.kongFist && frame.kongFist != previous_.kongFist) play(SoundEffect::KongThud);

        for (auto it = events.begin(); it != events.end(); ++it) {
            const auto& event = *it;
            const auto identity = [](const GameplayEvent& e) {
                return std::tie(e.type, e.hazard, e.barrelId, e.entityId, e.placementIndex);
            };
            if (std::any_of(events.begin(), it, [&](const auto& earlier) {
                    return identity(earlier) == identity(event);
                })) continue;

            switch (event.type) {
            case GameplayEventType::BarrelSpawned:
                play(event.specialRelease ? SoundEffect::SpecialRelease : SoundEffect::BarrelRelease, 0.30);
                break;
            case GameplayEventType::BlueBarrelReachedOil:
            case GameplayEventType::BarrelConsumedByOil:
            case GameplayEventType::CementTubConsumed: play(SoundEffect::OilFeed, 0.12); break;
            case GameplayEventType::OilDrumIgnited: play(SoundEffect::Ignition); break;
            case GameplayEventType::FireballSpawned:
            case GameplayEventType::FirefoxSpawned: play(SoundEffect::Fireball, 0.20); break;
            case GameplayEventType::HammerCollected: play(SoundEffect::HammerPickup); break;
            case GameplayEventType::HazardDestroyedByHammer: play(SoundEffect::Smash); break;
            case GameplayEventType::ItemCollected: play(SoundEffect::Collectible); break;
            case GameplayEventType::RivetRemoved: play(SoundEffect::Rivet); break;
            case GameplayEventType::SpringBounced: play(SoundEffect::SpringImpact, 0.32); break;
            case GameplayEventType::PlayerJumpedOverBarrel:
            case GameplayEventType::PlayerJumpedOverFireball:
            case GameplayEventType::PlayerJumpedOverCementTub:
            case GameplayEventType::PlayerJumpedOverSpring:
            case GameplayEventType::PlayerJumpedOverFirefox:
            case GameplayEventType::PlayerJumpedNearKong: play(SoundEffect::Clearance, 0.18); break;
            default: break;
            }
        }
    }
    previous_ = frame;
}
