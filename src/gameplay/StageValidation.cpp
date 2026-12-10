#include "gameplay/StageValidation.hpp"

#include "gameplay/HitboxCollision.hpp"
#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string_view>
#include <unordered_set>

namespace {
bool finite(Point point) { return std::isfinite(point.x) && std::isfinite(point.y); }

bool valid(Rect box) {
    return finite({box.x, box.y}) && finite({box.x + box.width, box.y + box.height}) &&
           box.width > 0 && box.height > 0;
}

bool contains(Rect box, Point point) {
    return point.x >= box.x && point.x < box.x + box.width &&
           point.y >= box.y && point.y < box.y + box.height;
}

bool covers(const PlatformSurface& surface, Point point) {
    return surface.active && surface.left.x <= point.x && point.x <= surface.right.x &&
           surface_collision::near(surface.heightAt(point.x), point.y);
}

bool crosses(const PlatformSurface& surface, Rect region) {
    const auto left = std::max(surface.left.x, region.x);
    const auto right = std::min(surface.right.x, region.x + region.width);
    if (!surface.active || left > right || left >= region.x + region.width) return false;
    const auto low = surface.heightAt(left);
    const auto high = surface.heightAt(right);
    return std::max(low, high) >= region.y && std::min(low, high) < region.y + region.height;
}
}

std::vector<std::string> validateStageConfiguration(
    const LevelGeometry& level, const BarrelCourse& barrels, const CombatCourse& combat,
    const StageMarkers& markers, const ConveyorCourse& conveyors,
    const ElevatorCourse& elevators, const RivetCourse& rivets) {
    std::vector<std::string> issues;
    const auto issue = [&](std::string_view field, std::size_t index, const char* message) {
        issues.push_back(std::string(field) + "[" + std::to_string(index) + "] " + message);
    };
    const auto each = [](const auto& values, const auto& check) {
        for (std::size_t i = 0; i < values.size(); ++i) check(values[i], i);
    };

    const Rect body = Player{}.hitbox();
    if (!valid(level.playfield) || level.playfield.width < body.width || level.playfield.height < body.height) {
        issues.emplace_back("playfield must be finite and large enough for the player");
    }
    each(level.platforms, [&](const auto& surface, auto i) {
        if (!finite(surface.left) || !finite(surface.right) || surface.right.x <= surface.left.x) {
            issue("platforms", i, "requires finite endpoints in increasing X order");
        }
        if (surface.elevator) issue("platforms", i, "moving supports are authored through elevatorShafts");
    });
    if (!issues.empty()) return issues;  // Support queries need valid geometry.

    ElevatorStage lifts;
    lifts.reset(level, elevators);
    const auto& live = lifts.geometry(level);
    const auto playerStart = [&](Point point) {
        return contains(level.playfield, point) && point.x >= level.playfield.x + body.width / 2.0 &&
               point.x <= level.playfield.x + level.playfield.width - body.width / 2.0 &&
               point.y >= level.playfield.y + body.height && surface_collision::playerSupportAt(live, point);
    };
    if (!playerStart(level.playerSpawn)) issues.emplace_back("playerSpawn lacks playable support at stage entry");
    each(markers.playerStarts, [&](Point point, auto i) {
        if (!playerStart(point)) issue("playerStarts", i, "lacks playable support at stage entry");
    });
    const auto fixedContact = [&](Point point) {
        return contains(level.playfield, point) && surface_collision::supportAt(level, point);
    };
    each(level.ladders, [&](const auto& ladder, auto i) {
        if (!std::isfinite(ladder.width) || !std::isfinite(ladder.topY) || !std::isfinite(ladder.bottomY) ||
            ladder.width <= 0 || ladder.topY >= ladder.bottomY ||
            !contains(level.playfield, {ladder.centerX, ladder.bottomY}) ||
            (ladder.visibleTopY && !(*ladder.visibleTopY >= ladder.topY && *ladder.visibleTopY <= ladder.bottomY))) {
            issue("ladders", i, "has invalid dimensions, position, or visible endpoints");
        } else if (((ladder.playerClimbable || ladder.complete || ladder.barrelPathOnIncomplete) &&
                    !fixedContact({ladder.centerX, ladder.bottomY})) ||
                   ((ladder.complete || ladder.barrelPathOnIncomplete) &&
                    !fixedContact({ladder.centerX, ladder.topY}))) {
            issue("ladders", i, "has an unsupported required endpoint");
        }
    });
    each(markers.goals, [&](const auto& goal, auto i) {
        if (!valid(goal.region) || !overlaps(goal.region, level.playfield)) {
            issue("goals", i, "requires a valid region intersecting the playfield");
            return;
        }
        if (goal.supportSurface && *goal.supportSurface >= live.platforms.size()) {
            issue("goals", i, "references a missing support surface");
            return;
        }
        const auto eligible = [&](const auto& surface) {
            return !goal.supportSurface || &surface == &live.platforms[*goal.supportSurface];
        };
        if (goal.topExitLadder) {
            if (*goal.topExitLadder < level.ladders.size()) {
                const auto& ladder = level.ladders[*goal.topExitLadder];
                const Point exit{ladder.centerX, ladder.topY};
                if (ladder.complete && ladder.playerClimbable && contains(goal.region, exit) &&
                    std::any_of(live.platforms.begin(), live.platforms.end(), [&](const auto& surface) {
                        return eligible(surface) && covers(surface, exit);
                    })) return;
            }
            issue("goals", i, "cannot be reached by the named ladder's top exit");
        } else if (std::none_of(live.platforms.begin(), live.platforms.end(), [&](const auto& surface) {
            if (!eligible(surface)) return false;
            if (!surface.elevator) return crosses(surface, goal.region);
            const auto& shaft = elevators.shafts[lifts.platforms()[surface.elevator->id].shaft];
            return overlaps(goal.region, {shaft.leftX, shaft.topY, shaft.width, shaft.bottomY - shaft.topY});
        })) {
            issue("goals", i, "does not meet a usable support surface");
        }
    });
    each(markers.paulineAnchors, [&](Point point, auto i) {
        if (!contains(level.playfield, point)) issue("paulineAnchors", i, "is outside the playfield");
    });
    const PlayerConfig player;
    const double jumpTime = 2 * player.jumpSpeed / player.gravity;
    const double pickupReachX = body.width / 2 + jumpTime * player.jumpHorizontalSpeed;
    const double pickupReachY = body.height + player.jumpSpeed * jumpTime / 4;
    each(markers.collectibles, [&](const auto& placement, auto i) {
        const auto region = Collectible{placement}.hitbox();
        if (!contains(level.playfield, placement.center) || !valid(region) || !overlaps(region, level.playfield)) {
            issue("collectibles", i, "needs an in-bounds center and a valid pickup region");
            return;
        }
        const double left = region.x - pickupReachX;
        const double right = region.x + region.width + pickupReachX;
        const double floor = region.y + region.height + pickupReachY;
        const auto plausible = [&](const auto& surface) {
            const auto from = std::max(left, surface.left.x);
            const auto to = std::min(right, surface.right.x);
            if (!surface.active || from > to) return false;
            const double y = surface.elevator ? elevators.shafts[lifts.platforms()[surface.elevator->id].shaft].topY :
                              std::min(surface.heightAt(from), surface.heightAt(to));
            return y <= floor;
        };
        if (std::none_of(live.platforms.begin(), live.platforms.end(), plausible)) {
            issue("collectibles", i, "has no nearby support within the default player's pickup reach");
        }
    });
    const auto ladderRefs = [&](const auto& refs, std::string_view field) {
        each(refs, [&](auto index, auto i) {
            if (index >= level.ladders.size()) issue(field, i, "references a missing ladder");
        });
    };
    ladderRefs(barrels.routing.eligibleLadders, "barrelLadders");
    ladderRefs(combat.fireballLadders, "fireballLadders");
    ladderRefs(rivets.firefoxes.ladders, "firefoxLadders");
    each(barrels.throwers, [&](const auto& thrower, auto i) {
        if (!contains(level.playfield, thrower.feet) || !fixedContact(thrower.releaseContact)) {
            issue("throwers", i, "needs an in-bounds anchor and supported rolling release");
        }
        if (thrower.openingOilDrum && *thrower.openingOilDrum >= barrels.oilDrums.size()) {
            issue("throwers", i, "references a missing opening oil drum");
        }
    });
    const auto regions = [&](const auto& boxes, std::string_view field) {
        each(boxes, [&](Rect box, auto i) {
            if (!valid(box) || !overlaps(level.playfield, box)) issue(field, i, "needs a valid playfield region");
        });
    };
    regions(barrels.oilDrums, "oilDrums");
    regions(elevators.lethalRegions, "lethalRegions");
    const auto enemies = [&](const auto& placements, std::string_view field) {
        each(placements, [&](const auto& spawn, auto i) {
            const auto hitbox = Fireball{0, spawn.feet, spawn.direction, {}}.hitbox();
            if (!fixedContact(spawn.feet) || hitbox.x < level.playfield.x ||
                hitbox.x + hitbox.width > level.playfield.x + level.playfield.width ||
                hitbox.y < level.playfield.y) issue(field, i, "needs supported in-bounds enemy feet");
        });
    };
    enemies(combat.fireballSpawns, "fireballSpawns");
    enemies(rivets.firefoxes.spawns, "firefoxSpawns");
    each(combat.hammerCenters, [&](Point point, auto i) {
        if (!contains(level.playfield, point)) issue("hammerCenters", i, "is outside the playfield");
    });
    each(combat.oilFireballSpawns, [&](const auto& spawn, auto i) {
        if (spawn && (i >= barrels.oilDrums.size() || *spawn >= combat.fireballSpawns.size())) {
            issue("oilFireballSpawns", i, "requires an existing drum and fireball spawn");
        }
    });
    each(combat.oilRules, [&](const auto& rule, auto i) {
        if (i >= barrels.oilDrums.size() ||
            (rule.lethalFlame && (!valid(*rule.lethalFlame) || !overlaps(level.playfield, *rule.lethalFlame)))) {
            issue("oilRules", i, "requires an existing drum and a valid optional flame region");
        }
    });
    each(combat.timedFireballs, [&](const auto& timer, auto i) {
        if (timer.spawn >= combat.fireballSpawns.size() ||
            (timer.burningDrum && *timer.burningDrum >= barrels.oilDrums.size())) {
            issue("timedFireballs", i, "references a missing spawn or burning drum");
        }
    });

    std::unordered_set<std::size_t> beltPlatforms, movingLadders;
    each(conveyors.belts, [&](const auto& belt, auto i) {
        if (belt.platform >= level.platforms.size() || !beltPlatforms.insert(belt.platform).second) {
            issue("belts", i, "references a missing or duplicate platform");
        }
    });
    each(conveyors.ladders, [&](const auto& ladder, auto i) {
        if (ladder.ladder >= level.ladders.size() || !level.ladders[ladder.ladder].complete ||
            !movingLadders.insert(ladder.ladder).second) {
            issue("retractableLadders", i, "references a missing, incomplete, or duplicate base ladder");
        }
    });
    {
        ConveyorStage belts;
        belts.reset(level, conveyors);
        each(conveyors.tubRoutes, [&](const auto& route, auto i) {
            if (!belts.validTubRoute(i)) issue("tubRoutes", i, "requires adjoining flat belt sections");
            for (const auto& end : route.destinations) {
                if (!valid(end.region) || (end.oilDrum && *end.oilDrum >= barrels.oilDrums.size())) {
                    issue("tubRoutes", i, "has an invalid destination region or oil drum reference");
                }
            }
        });
        if (conveyors.kong && !belts.kong()) issues.emplace_back("conveyor Kong needs a valid travel surface and X range");
    }
    each(conveyors.tubSpawns, [&](const auto& spawn, auto i) {
        if (spawn.route >= conveyors.tubRoutes.size() || spawn.platform >= level.platforms.size()) {
            issue("tubSpawns", i, "references a missing route or platform");
            return;
        }
        const auto& surfaces = conveyors.tubRoutes[spawn.route].platforms;
        const auto& support = level.platforms[spawn.platform];
        if (std::find(surfaces.begin(), surfaces.end(), spawn.platform) == surfaces.end() ||
            !(spawn.x >= support.left.x && spawn.x <= support.right.x)) {
            issue("tubSpawns", i, "is outside its route's supporting section");
        }
    });
    each(elevators.shafts, [&](const auto& shaft, auto i) {
        if (std::none_of(lifts.platforms().begin(), lifts.platforms().end(), [i](const auto& platform) {
                return platform.shaft == i;
            }) || !(shaft.leftX < level.playfield.x + level.playfield.width &&
                     shaft.leftX + shaft.width > level.playfield.x &&
                     shaft.topY < level.playfield.y + level.playfield.height && shaft.bottomY > level.playfield.y)) {
            issue("elevatorShafts", i, "has invalid travel, spacing, boundaries, or platform dimensions");
        }
    });
    each(elevators.springs, [&](const auto& spring, auto i) {
        if (!contains(level.playfield, spring.origin) || !std::isfinite(spring.retireX) ||
            !(spring.speed > 0 && spring.bouncePeriod > 0 && spring.retireSpeed > 0 &&
              spring.minOffset <= spring.maxOffset && spring.removalY > spring.origin.y)) {
            issue("springSpawns", i, "has invalid origin, motion, offset range, or retirement");
        }
    });
    each(rivets.collapseSurfaces, [&](auto index, auto i) {
        if (index >= level.platforms.size()) issue("collapseSurfaces", i, "references a missing fixed platform");
    });
    try {
        RivetStage check;
        check.reset(level, rivets, RivetReset::RestoreAll);
    } catch (const std::invalid_argument& error) {
        issues.emplace_back(std::string("rivets ") + error.what());
    }
    return issues;
}
