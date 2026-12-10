#include "gameplay/OilDrum.hpp"

#include <algorithm>

OilDrum::OilDrum(OilConfig config) : config_(config) {}

void OilDrum::reset() {
    setLit(false);
    consumedThisTick_.clear();
    consumptionFlash_ = 0.0;
}

void OilDrum::acceptCementTub() {
    consumptionFlash_ = 0.24;
}

void OilDrum::setLit(bool lit) {
    if (lit != this->lit()) {
        state_ = lit ? OilState::Burning : OilState::Unlit;
        age_ = 0.0;
        pending_.clear();
    }
}

void OilDrum::acceptBlue(std::size_t barrelId, std::size_t active, std::size_t capacity,
                         std::vector<GameplayEvent>& events, std::size_t drumIndex) {
    if (std::find(consumedThisTick_.begin(), consumedThisTick_.end(), barrelId) != consumedThisTick_.end()) {
        return;
    }
    consumedThisTick_.push_back(barrelId);
    const bool opening = !lit();
    if (opening) {
        state_ = OilState::Igniting;
        age_ = 0.0;
        events.push_back({GameplayEventType::OilDrumIgnited, barrelId, 0, HazardKind::Barrel,
                          DeathCause::None, {}, drumIndex});
    }
    if (active + pending_.size() < capacity) {
        pending_.push_back(opening ? std::max(config_.openingSpawnDelay, config_.ignitionDuration) :
                                     config_.nextSpawnDelay);
    }
}

std::size_t OilDrum::advance(double seconds, bool allowSpawn) {
    // The barrel producer retires arrivals after publishing the current batch.
    consumedThisTick_.clear();
    consumptionFlash_ = std::max(0.0, consumptionFlash_ - seconds);
    if (!lit()) {
        return 0;
    }
    age_ += seconds;
    if (state_ == OilState::Igniting && age_ >= config_.ignitionDuration) {
        state_ = OilState::Burning;
    }
    if (!allowSpawn) return 0;
    for (auto& remaining : pending_) {
        remaining -= seconds;
    }
    if (state_ != OilState::Burning) {
        return 0;
    }
    const auto ready = std::remove_if(pending_.begin(), pending_.end(), [](double t) { return t <= 0.0; });
    const auto count = static_cast<std::size_t>(pending_.end() - ready);
    pending_.erase(ready, pending_.end());
    return count;
}
