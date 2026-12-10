#include "levels/NewGameLevels.hpp"
#include "ui/GameSession.hpp"

#include <array>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>

namespace {
using Event = GameplayEventType;

void check(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

void releaseBasedBonus() {
    ui::GameSession run;
    run.beginBoard(BoardType::Barrels);
    for (int tick = 0; tick < 2028; ++tick) run.advanceBoardClock({}, true);
    check(run.remainingBonus() == 5000 && run.hazardDifficulty() == 2 && run.progress().cycle == 1,
          "barrel bonus ignores the timer while internal difficulty advances");
    const GameplayEvent release{Event::BarrelSpawned, 1, 0, HazardKind::Barrel,
                               DeathCause::None, {}, 0};
    run.advanceBoardClock({release, release, {Event::BarrelSpawned, 2}}, true);
    check(run.remainingBonus() == 4900, "only actual emitter releases charge the bonus, once");
    const auto payout = run.awardCompletionBonus();
    check(payout == 4900 && run.score() == 4900 && run.awardCompletionBonus() == 0,
          "completion snapshots the qualifying remainder exactly once");
    for (int tick = 0; tick < 1000; ++tick) run.advanceBoardClock({}, true);
    check(run.remainingBonus() == 4900 && run.score() == 4900 &&
          run.consume({Event::PlayerJumpedOverBarrel, 5}) == 0,
          "cinematic time cannot reduce the bonus or post a gameplay award");
    run.beginBoard(BoardType::Rivets);
    const auto index = run.progress().heightIndex();
    run.consume({Event::PlayerDeathStarted});
    run.consume({Event::PlayerDeathStarted});
    run.beginBoard(BoardType::Rivets);
    check(run.remainingBonus() == 5000 && run.hazardDifficulty() == 1 && run.lives() == 2 &&
          run.score() == 4900 && run.progress().heightIndex() == index, "retry resets only the attempt");
}

void timedExpiry() {
    ui::GameSession run;
    run.beginBoard(BoardType::Rivets);
    for (int i = 0; i < 118; ++i) check(!run.advanceBoardClock({}, true), "bonus is still active");
    check(run.remainingBonus() == 5000, "L=01 has a 119-project-tick period");
    run.advanceBoardClock({}, true);
    check(run.remainingBonus() == 4900, "the first elapsed period deducts one notch");
    for (int i = 0; i < 49 * 119; ++i) check(!run.advanceBoardClock({}, true), "even the zero edge has a grace period");
    check(run.remainingBonus() == 0, "timer stops at zero");
    for (int i = 0; i < 252; ++i) check(!run.advanceBoardClock({}, true), "expiry grace lasts 253 ticks");
    check(!run.advanceBoardClock({}, false) && !run.advanceBoardClock({}, false), "expiry waits through a jump");
    check(run.advanceBoardClock({}, true) && !run.advanceBoardClock({}, true),
          "expiry notifies exactly once after Mario lands");
    const GameplayEvent death{Event::PlayerDeathStarted, 0, 0, HazardKind::None, DeathCause::BonusExpired};
    run.consumeTick({death, death, {Event::RivetRemoved, 0, 6}});
    check(run.lives() == 2 && run.score() == 0 && run.awardCompletionBonus() == 0,
          "expiry uses the regular life and scoring guards");

    run.beginBoard(BoardType::Elevators);
    for (int i = 0; i < 50 * 119 + 252; ++i) run.advanceBoardClock({}, true);
    check(!run.advanceBoardClock({}, true, true), "a legitimate same-tick goal wins over expiry");
    check(run.awardCompletionBonus() == 0 && run.lives() == 2 &&
          !run.advanceBoardClock({}, true), "zero-point completion still closes the board exactly once");
}

void cumulativeCampaignAndCollectibles() {
    const auto& levels = newGameLevels();
    ui::BoardProviders providers{};
    for (std::size_t i = 0; i < levels.size(); ++i) providers[static_cast<std::size_t>(levels[i].board)] = i;
    ui::GameSession run;
    run.reset(providers);
    constexpr std::array bonuses{5000u, 6000u, 7000u, 8000u, 8000u, 8000u};
    constexpr std::array durations{119u, 99u, 79u, 59u, 59u, 59u};
    constexpr std::array prize{300u, 500u, 800u, 800u, 800u, 800u};
    std::uint64_t total = 0;
    for (unsigned cycle = 1; cycle <= bonuses.size(); ++cycle) {
        for (const auto board : ui::usBoardOrder(cycle)) {
            check(run.progress().cycle == cycle && levels[run.levelIndex()].board == board,
                  "cycle and board type match the route even at repeated barrel slots");
            run.beginBoard(board);
            check(run.startingBonus() == bonuses[cycle - 1] && run.remainingBonus() == run.startingBonus() &&
                  run.hazardDifficulty() == static_cast<int>(std::min(cycle, 5u)), "global cycle sets the opening bonus and band");
            GameplayEvent collected{Event::ItemCollected};
            collected.placementIndex = 0;
            collected.collectibleKind = CollectibleKind::Hat;
            check(run.consume(collected) == prize[cycle - 1] && run.consume(collected) == 0,
                  "the global-cycle collectible tier applies once even at placement zero");
            total += prize[cycle - 1];
            if (board == BoardType::Rivets) {
                check(run.consume({Event::RivetRemoved, 0, 1}) == 100 &&
                      run.consume({Event::RivetRemoved, 0, 1}) == 0, "rivet removal awards 100 once");
                total += 100;
            }
            if (board != BoardType::Barrels) {
                for (unsigned i = 0; i < durations[cycle - 1] - 1; ++i) run.advanceBoardClock({}, true);
                check(run.remainingBonus() == bonuses[cycle - 1], "timed period matches the current starting bonus");
                run.advanceBoardClock({}, true);
                check(run.remainingBonus() == bonuses[cycle - 1] - 100, "one period pays one notch");
            }
            total += run.remainingBonus();
            run.awardCompletionBonus();
            check(run.score() == total && run.advanceLevel(providers), "the cumulative score carries into the next board");
        }
        check(run.progress().cycle == cycle + 1, "only the route's final rivet board starts the next cycle");
    }
    check(run.lives() == 4 && ui::GameSession::startingBonusFor(std::numeric_limits<unsigned>::max()) == 8000,
          "later cycles stay capped and the extra life is one per run");
}

void awardTiersAndDeduplication() {
    ui::GameSession run;
    const std::array clearances{
        GameplayEvent{Event::PlayerJumpedOverBarrel, 1, 0, HazardKind::Barrel},
        GameplayEvent{Event::PlayerJumpedOverFireball, 0, 1, HazardKind::Fireball},
        GameplayEvent{Event::PlayerJumpedOverCementTub, 0, 1, HazardKind::CementTub},
        GameplayEvent{Event::PlayerJumpedOverSpring, 0, 1, HazardKind::Spring},
        GameplayEvent{Event::PlayerJumpedOverFirefox, 0, 1, HazardKind::Firefox}
    };
    constexpr std::array expected{100u, 300u, 500u, 500u, 500u};
    for (std::size_t i = 0; i < expected.size(); ++i) {
        run.reset();
        std::vector<GameplayEvent> batch(clearances.begin(), clearances.begin() + i + 1);
        batch.push_back(batch.front());
        const auto awards = run.consumeTick(batch);
        check(awards.size() == 1 && awards.front().points == expected[i] &&
              run.consumeTick(batch).empty(), "a safe jump groups unique hazards into one capped award");
    }
    auto crossing = clearances.front();
    crossing.jumpAwardId = 1;
    check(run.consume(crossing) == 100 && run.consume(crossing) == 0, "a landing ID prevents repeat credit");
    ++crossing.jumpAwardId;
    check(run.consume(crossing) == 100, "a later safe jump over the same live hazard is a separate interaction");

    run.reset();
    std::set<std::uint64_t> special;
    for (std::size_t id = 1; id <= 96; ++id) {
        GameplayEvent blue{Event::HazardDestroyedByHammer, id, 0, HazardKind::Barrel};
        blue.blueBarrel = true;
        special.insert(run.consume(blue));
        check(run.consume(blue) == 0, "a repeat event neither pays nor rerolls a hammer award");
    }
    check(special == std::set<std::uint64_t>{300, 500, 800}, "special hammer targets can produce all three tiers");
    check(run.consume({Event::HazardDestroyedByHammer, 97, 0, HazardKind::Barrel}) == 300,
          "wood hammer target uses the fixed award");
    check(run.consume({Event::BarrelConsumedByOil, 98, 0, HazardKind::Barrel}) == 0,
          "ordinary barrel consumption generates no payout");
    check(run.consumeTick({{Event::PlayerJumpedNearKong}, {Event::PlayerJumpedNearKong}}).size() == 1 &&
          run.consume({Event::PlayerJumpedNearKong}) == 100, "distinct safe Kong proximity jumps remain eligible");
}
}

int main() {
    try {
        releaseBasedBonus();
        timedExpiry();
        cumulativeCampaignAndCollectibles();
        awardTiersAndDeduplication();
        std::cout << "Validated bonus, expiry, cumulative campaign and score tiers.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
