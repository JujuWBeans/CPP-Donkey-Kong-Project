#pragma once

#include "gameplay/GameplayEvent.hpp"

#include <unordered_set>
#include <vector>

enum class OilState { Unlit, Igniting, Burning };

struct OilConfig {
    double ignitionDuration = 0.30;
    double openingSpawnDelay = 0.85;
    double nextSpawnDelay = 0.40;
};

class OilDrum {
public:
    explicit OilDrum(OilConfig config = {});
    void reset();
    void setLit(bool lit);
    void acceptCementTub();
    void acceptBlue(std::size_t barrelId, std::size_t active, std::size_t capacity,
                    std::vector<GameplayEvent>& events, std::size_t drumIndex = 0);
    std::size_t advance(double seconds);

    OilState state() const { return state_; }
    bool lit() const { return state_ != OilState::Unlit; }
    double age() const { return age_; }
    std::size_t pending() const { return pending_.size(); }
    double consumptionFlash() const { return consumptionFlash_; }

private:
    OilConfig config_;
    OilState state_ = OilState::Unlit;
    double age_ = 0.0;
    double consumptionFlash_ = 0.0;
    std::vector<double> pending_;
    std::unordered_set<std::size_t> consumed_;
};
