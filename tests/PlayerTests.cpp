#include "gameplay/Player.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;

void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool near(double actual, double expected) {
    return std::abs(actual - expected) < 0.00001;
}

void steps(Player& player, const LevelGeometry& level, PlayerInput input, int count) {
    for (int i = 0; i < count; ++i) {
        player.update(input, level, tick);
        input.jumpPressed = false;
    }
}

void walkAndJump() {
    LevelGeometry level{{0, 0, 224, 256}, {70, 200}, {{{0, 200}, {224, 200}}}, {}};
    Player player;
    player.reset(level);
    check(player.grounded() && near(player.hitbox().y, 184), "grounded spawn and hitbox anchor");
    steps(player, level, {1}, 2);
    check(near(player.feet().x, 72), "first two walk ticks displace one pixel each");
    steps(player, level, {1}, 1);
    check(near(player.feet().x, 72), "the pose tick has no walking displacement");
    steps(player, level, {1}, 57);
    check(near(player.feet().x, 110) && player.state() == PlayerState::Walking,
          "sustained walk measures 40 logical pixels per second");
    check(player.facing() == Facing::Right && player.animationTime() > 0, "right-facing walk animation");
    steps(player, level, {-1}, 60);
    check(near(player.feet().x, 70) && player.facing() == Facing::Left, "walk left and change facing");
    steps(player, level, {}, 3);
    check(near(player.feet().x, 70) && player.state() == PlayerState::Idle &&
          near(player.animationTime(), 0), "released or neutral input stops on ground");

    steps(player, level, {0, 0, true}, 1);
    check(player.state() == PlayerState::Jumping && player.velocity().y < 0 && !player.grounded(),
          "jump starts upward off the floor");
    steps(player, level, {1, 0, true}, 1);
    check(near(player.velocity().y, -110) && near(player.feet().x, 70),
          "second jump edge is ignored and a vertical jump keeps zero horizontal speed");
    double apex = player.feet().y;
    for (int i = 0; i < 45; ++i) {
        steps(player, level, {1}, 1);
        apex = std::min(apex, player.feet().y);
        if (player.grounded()) {
            break;
        }
    }
    check(player.grounded() && near(player.feet().y, 200) && near(player.velocity().y, 0),
          "vertical jump lands at the surface and clears vertical speed");
    check(apex < 188 && apex > 184 && near(player.feet().x, 70), "compact jump height and zero drift");
    steps(player, level, {}, 90);
    check(player.state() == PlayerState::Idle, "no new jump without another press edge");

    steps(player, level, {-1, 0, true}, 1);
    steps(player, level, {1}, 8);
    check(near(player.feet().x, 70 - 56.0 * 9 * tick) && player.facing() == Facing::Left,
          "directional jump keeps launch speed and facing under opposite input");
    player.reset(level);
    check(near(player.feet().x, 70) && near(player.velocity().x, 0) && player.grounded() &&
          player.facing() == Facing::Right, "reset clears movement and restores facing");
}

void jumpHeightAndFallTiming() {
    const LevelGeometry level{{0, 0, 224, 256}, {80, 180}, {{{8, 180}, {216, 180}}}, {}};
    const auto sample = [&level](Player player, double expectedVelocity) {
        player.reset(level);
        player.update({1, 0, true}, level, tick);
        check(near(player.velocity().y, expectedVelocity) && near(player.velocity().x, 56),
              "first jump tick has the measured velocity and unchanged horizontal speed");
        double height = 0;
        int frames = 1;
        while (!player.grounded() && frames < 60) {
            height = std::max(height, 180 - player.feet().y);
            player.update({-1, 0, true}, level, tick);
            ++frames;
        }
        check(frames == 28 && near(player.feet().x - 80, 26.1333333333) &&
              near(player.feet().y, 180), "duration, distance, air restrictions and landing are preserved");
        return height;
    };
    PlayerConfig baseline;
    baseline.jumpHeightScale = 1.0;
    const double previous = sample(Player(baseline), -108.0);
    const double adjusted = sample(Player{}, -118.8);
    check(near(previous, 13.0666666667) && near(adjusted, 14.3733333333) &&
          near(adjusted / previous, 1.10), "the measured jump apex grows by ten percent");

    auto falling = level;
    falling.playerSpawn.y = 146;
    Player before(baseline);
    Player after;
    before.reset(falling);
    after.reset(falling);
    for (int i = 0; i < 32; ++i) {
        before.update({}, falling, tick);
        after.update({}, falling, tick);
        check(near(before.feet().y, after.feet().y) && near(before.fallDistance(), after.fallDistance()),
              "an ordinary fall retains its acceleration, travel and impact measurement");
    }
}

void slopesAndEdges() {
    const LevelGeometry level{
        {0, 0, 224, 256}, {12, 100},
        {{{0, 220}, {224, 220}}, {{12, 100}, {40, 100}}, {{40, 100}, {72, 88}},
         {{72, 88}, {94, 106}}, {{94, 106}, {116, 106}}},
        {}
    };
    Player player;
    player.reset(level);
    for (int i = 0; i < 153; ++i) {
        steps(player, level, {1}, 1);
        const auto feet = player.feet();
        const auto surface = std::find_if(level.platforms.begin() + 1, level.platforms.end(),
            [feet](const auto& segment) { return segment.left.x <= feet.x && feet.x <= segment.right.x; });
        check(surface != level.platforms.end() && player.grounded() &&
              near(feet.y, surface->heightAt(feet.x)), "walk stays on a joined flat or sloped segment");
    }
    steps(player, level, {-1}, 147);
    check(player.grounded() && near(player.feet().y, 100), "reverse across both slopes and seams");
    steps(player, level, {1}, 160);
    check(player.state() == PlayerState::Falling && player.feet().x > 116, "walk off the platform edge");
    steps(player, level, {}, 75);
    check(player.grounded() && near(player.feet().y, 220), "land on the lower platform after the drop");
    steps(player, level, {1}, 300);
    check(near(player.feet().x, 218) && player.state() == PlayerState::Idle,
          "playfield edge stops the hitbox");

    LevelGeometry gap{{0, 0, 224, 256}, {40, 100},
                      {{{12, 100}, {40, 100}}, {{40.5, 100}, {80, 100}}}, {}};
    player.reset(gap);
    steps(player, gap, {1}, 1);
    check(!player.grounded() && player.feet().y > 100, "a small unsupported gap breaks ground contact");
}

void sweptLandings() {
    PlayerConfig fastFall;
    fastFall.gravity = 72000;
    fastFall.maxFallSpeed = 5000;
    Player player(fastFall);
    LevelGeometry level{{0, 0, 224, 256}, {50, 44},
                        {{{40, 59}, {90, 59}}, {{40, 50}, {90, 55}}}, {}};
    player.reset(level);
    steps(player, level, {}, 1);
    check(player.grounded() && near(player.feet().y, 51),
          "sweep picks the earliest sloped crossing despite platform order and high speed");

    fastFall.walkSpeed = 400; // 600 px/s on the first displacement tick.
    Player fastWalker(fastFall);
    level.playerSpawn = {20, 100};
    level.platforms = {{{12, 100}, {20, 100}}, {{24, 110}, {26, 110}}};
    fastWalker.reset(level);
    steps(fastWalker, level, {1}, 1);
    check(fastWalker.grounded() && near(fastWalker.feet().x, 25) && near(fastWalker.feet().y, 110),
          "diagonal sweep lands on a narrow platform between the old and proposed X positions");

    level.playerSpawn = {49, 150};
    level.platforms = {{{0, 150}, {100, 150}}, {{40, 142}, {60, 142}}};
    Player normalJump;
    normalJump.reset(level);
    steps(normalJump, level, {0, 0, true}, 8);
    check(normalJump.state() == PlayerState::Jumping && normalJump.feet().y < 142,
          "jump passes upward through a one-way surface");
    steps(normalJump, level, {}, 40);
    check(normalJump.grounded() && near(normalJump.feet().y, 142),
          "descending jump lands on that elevated surface");

    level.playerSpawn = {50, 30};
    level.platforms = {{{0, 220}, {224, 220}}};
    normalJump.reset(level);
    steps(normalJump, level, {}, 40);
    check(normalJump.state() == PlayerState::Falling && near(normalJump.velocity().y, 160),
          "long falls reach the configured terminal velocity");
}

void ladders() {
    LevelGeometry level{{0, 0, 224, 256}, {62, 172.4},
                        {{{20, 90}, {120, 110}}, {{20, 164}, {120, 184}}},
                        {{65, 10, 99, 173}}};
    Player player;
    player.reset(level);
    steps(player, level, {1, -1}, 1);
    check(player.state() == PlayerState::Climbing && near(player.feet().x, 62.8),
          "enter uphill with gradual ladder alignment");
    check(!near(player.feet().y, 172.4) && near(player.animationTime(), 0),
          "following the slope during lateral alignment does not start the climb cycle");
    steps(player, level, {1, -1}, 22);
    check(player.state() == PlayerState::Climbing && near(player.feet().x, 65) &&
          player.feet().y < 173 && !player.grounded() && player.animationTime() > 0,
          "climb up the sloped-platform ladder with horizontal input ignored");
    const auto pausedFeet = player.feet();
    const auto pausedTime = player.animationTime();
    steps(player, level, {1, 0, true}, 15);
    check(player.state() == PlayerState::Climbing && near(player.feet().x, pausedFeet.x) &&
          near(player.feet().y, pausedFeet.y) && near(player.animationTime(), pausedTime) &&
          near(player.velocity().y, 0), "release stops gravity and animation, and jump is ignored");
    steps(player, level, {0, -1}, 120);
    check(player.state() == PlayerState::Idle && near(player.feet().y, 99),
          "top exit grounds on the slope and held up does not reenter");
    steps(player, level, {1}, 3);
    check(player.state() == PlayerState::Walking && player.feet().x > 65, "walk away from a ladder");
    steps(player, level, {0, 1}, 120);
    check(player.state() == PlayerState::Idle && near(player.feet().x, 65) &&
          near(player.feet().y, 173), "align from the top and exit onto the lower slope");
    steps(player, level, {1, 1}, 12);
    check(player.state() == PlayerState::Walking && player.feet().x > 72,
          "held down at the bottom allows walking and cannot reenter");

    level.platforms.erase(level.platforms.begin());
    player.reset(level);
    steps(player, level, {0, -1}, 140);
    check(player.state() == PlayerState::Climbing && near(player.feet().y, 99),
          "a ladder end without support stops without dismounting");
    steps(player, level, {0, 1}, 120);
    check(player.grounded() && near(player.feet().y, 173), "reverse to a supported ladder end");
}

void ladderAtSlopeSeam() {
    const LevelGeometry level{
        {0, 0, 224, 256}, {62, 173.6},
        {{{20, 95}, {65, 100}}, {{65, 100}, {100, 88}},
         {{20, 182}, {65, 173}}, {{65, 173}, {100, 184}}},
        {{65, 10, 100, 173}}
    };
    Player player;
    player.reset(level);
    steps(player, level, {0, -1}, 5);
    check(player.state() == PlayerState::Climbing && near(player.feet().x, 65) &&
          player.feet().y < 173 && player.animationTime() > 0, "center at the lower seam and climb");
    player.reset(level);
    check(player.grounded() && near(player.feet().x, 62) && near(player.feet().y, 173.6) &&
          near(player.velocity().x, 0) && near(player.velocity().y, 0) &&
          near(player.animationTime(), 0), "reset from a ladder restores the spawn and clears animation");
    steps(player, level, {0, -1}, 125);
    check(player.grounded() && near(player.feet().y, 100), "dismount at the upper seam");
    steps(player, level, {1}, 3);
    check(player.grounded() && player.feet().y < 100, "walk uphill from the seam after dismount");
    steps(player, level, {0, 1}, 125);
    check(player.grounded() && near(player.feet().x, 65) && near(player.feet().y, 173),
          "reenter from the other slope and dismount at the bottom seam");
}

void brokenLadder() {
    LevelGeometry level{{0, 0, 224, 256}, {60, 160},
                        {{{20, 96}, {140, 96}}, {{20, 160}, {140, 160}}},
                        {{60, 10, 96, 160, true, false, true}}};
    Player player;
    player.reset(level);
    steps(player, level, {0, -1}, 120);
    check(player.state() == PlayerState::Climbing && near(player.feet().y, 128),
          "a climbable broken ladder stops at its lower stub");
    steps(player, level, {}, 15);
    check(near(player.feet().y, 128) && near(player.velocity().y, 0), "waiting on a stub is stable");
    steps(player, level, {0, 1}, 60);
    check(player.grounded() && near(player.feet().y, 160), "reverse to the lower platform");

    level.ladders.front().visibleTopY = 137;
    player.reset(level);
    steps(player, level, {0, -1}, 60);
    check(near(player.feet().y, 137), "authored lower stub endpoint overrides the midpoint");
    level.playerSpawn.y = 96;
    player.reset(level);
    steps(player, level, {0, 1}, 60);
    check(player.grounded() && near(player.feet().y, 96), "no upper entry into a disconnected lower stub");
}
}  // namespace

int main() {
    try {
        walkAndJump();
        jumpHeightAndFallTiming();
        slopesAndEdges();
        sweptLandings();
        ladders();
        ladderAtSlopeSeam();
        brokenLadder();
        std::cout << "Passed walking/jumping, slopes/edges, swept landings, and ladders.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
