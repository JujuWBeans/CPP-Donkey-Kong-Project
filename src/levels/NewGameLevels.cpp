#include "levels/NewGameLevels.hpp"

#include "levels/GirderStage.hpp"

const std::vector<LevelDefinition>& newGameLevels() {
    static const std::vector<LevelDefinition> levels{
        girderStage(),
        // Add another level factory here to append it to New Game.
    };
    return levels;
}
