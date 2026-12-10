#include "levels/NewGameLevels.hpp"

#include "levels/GirderStage.hpp"
#include "levels/ElevatorBoard.hpp"
#include "levels/RivetBoard.hpp"

const std::vector<LevelDefinition>& newGameLevels() {
    static const std::vector<LevelDefinition> levels{
        girderStage(),
        elevatorBoard(),
        rivetBoard(),
    };
    return levels;
}
