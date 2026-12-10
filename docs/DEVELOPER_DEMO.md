# Developer Demo

Choose **Demo** from the main menu. Select with arrows or W/S and Enter, or click a row. The production choices use the same `LevelDefinition` as New Game. Girder Climb, Hoist Yard, and Boltworks are playable. The production conveyor board is currently unavailable. The four labeled laboratories remain available, including the Conveyor Lab.

| Control | Action |
| --- | --- |
| F1 | Show or close the controls and hazard count panel. |
| F2 | Open the board selector. Escape leaves the selector for the main menu. |
| Home, F6, F7, F8 | Load Girder Climb, conveyors, Hoist Yard, or Boltworks. F6 loads the Conveyor Lab while the production board is unavailable. |
| F3 | Draw collision and ladder guides, and show stage-specific telemetry in the window title. |
| F4 | Open the live spawn panel. |
| P, F5 | Pause or resume. Each F5 press while paused runs one fixed update. Hold a direction or press Space before stepping to test input, or step a character sequence. |
| B, T, Delete | Toggle combat, toggle all automatic hazard schedules, or clear active hazards and turn off automatic spawning. Lifts, belts and moving ladders continue in movement-only tests. |
| R, 1–5 | Reload the current board, or select the internal test difficulty. |
| Z, X, C, F, O | Release a wood roller, wild drop or blue drop, spawn a fireball from a valid authored start, or toggle the first oil drum. |
| Brackets, G | Browse current deck indices, then move Mario to the selected supported deck center. The authored selection moves him to the stage start. |
| F9 | Open the sprite viewer. P pauses it, Left/Right step by 1/60 s, F changes Mario's facing, and F3 toggles guides. |
| V | Open the sequence selector for the opening, height record, the four board completions, Mario's death, Pauline's reunion and ordinary rescue. |
| Escape | Close a panel or viewer, or leave Demo for the main menu. |

The spawn panel uses Up/Down to choose an object and Left/Right to choose an active platform index or the authored start. Press D to change facing for barrels placed on a selected deck and Enter to spawn. Wood, blue and wild barrels have preset trajectories. Fireballs, Firefoxes, tubs and springs use valid stage-defined routes or starts. A tub may be unavailable until its belt turns. Fireballs reject starts occupied by Mario. Hammer, purse, hat and parasol placements use a supported deck center and can be picked up in gameplay. If a route or position is unavailable, the panel reports it. The sprite viewer can display examples independently of all level constraints.

In the sequence selector use Left/Right to change the height or the conveyor Kong starting position. On the height row, 1–5 chooses a route cycle. During a preview use P to pause, F5 to step while paused, R to replay and F3 for guides and character origins. V returns to the sequence selector and Escape restores the stage attempt. [Cinematic testing](CINEMATICS.md#demo-and-validation)

Both game modes use the same stage loader, fixed-step update and renderer. Demo attempts can die and retry without spending production lives or scoring into the campaign. Leaving Demo clears its selections.

Use `ctest --test-dir build -R developer_tools --output-on-failure` to verify the shared loader, valid and invalid spawn requests, paused/effective ticks, moving apparatus with auto-spawn disabled, and state cleanup. Use the regular executable for keyboard and mouse checks.
