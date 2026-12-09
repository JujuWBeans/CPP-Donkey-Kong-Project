# Phase 6A visual design

## Initial audit

Phase 6A starts from `816d132`, which includes the four gameplay fixtures and the rivet defeat sequence. The Allegro application draws embedded text grids and primitives to a 224 × 256 canvas. The player, thrower, enemy, and presentation clocks already run on simulation time. There are no imported sprite bitmaps or runtime sprite searches to maintain.

| Area | Finding before the pass |
| --- | --- |
| Mario | Blue overalls and a cap lamp suggested a different era. The same tucked jump covered both launch types. The hammer moved independently of his arms, and the final death frame was the falling pose rotated sideways. |
| Kong | Muted brown and green separated Kong from the warmer, higher-contrast palette. Holds, throws, escape, and defeat reused a narrow set of body silhouettes. |
| Pauline and pickups | The teal dress, small help marks, and common pickup colors made individual actions and objects hard to identify at game scale. |
| Hazards | Rolling barrel bands and wild drops needed more readable forms. Both flame enemies used similar interior colors. Oil flames used a generic placement even where a stage supplied a lethal region. |
| Devices | The belt animation, telescoping ladder, elevator top, spring phase, and rivet visibility already corresponded to runtime geometry. Their highlights and scale needed a common treatment. |
| Layering | Combat drew pickups, enemies, flashes, and the hammer together after Mario. Splitting world objects from foreground feedback would help keep the player and the live attack area readable. |

The supplied screenshots inform clothing color, relative character scale, and how poses read at low resolution. The artwork will stay code-authored with original silhouettes and frames. [Original arcade screenshots](https://www.mobygames.com/game/574/donkey-kong/screenshots/arcade/651779/) · [Arcade Archives reference](https://www.arcadearchives.com/en/title/aca-059/)

## Artwork and frame anchors

| Object | Drawing convention |
| --- | --- |
| Mario | 14 × 16 frames share a bottom-center anchor on Mario's feet. The collapsed pose uses a 16 × 8 frame on that same anchor. Red cap and overalls, a blue shirt, a visible nose and mustache, and compact feet keep the profile readable. The 12 × 16 collision box stays independent. |
| Kong | 34 × 28 poses share the actor's stage-authored foot anchor. Warmer brown fur and tan chest, fists, and muzzle separate him from the foreground. A low reach precedes the hold. The barrel is visible in the hands during the hold and transfers to the released entity on the existing thrower state transition. The final defeated sprite uses 34 × 16 on the authored landing anchor. |
| Pauline | 12 × 16 frames share the actor anchor. Rose fabric and a warm hair sweep distinguish her from hazards. Existing idle, carried, and rescued states select different frames. The 3.2-second lab help cycle includes an early pixel-letter call and a late distress mark. Exact arcade help timing was outside the pass. |
| Barrels and flame enemies | Barrel art is 10 × 8 with wood, blue, upright, and wild silhouettes on the contact anchor. Rolling changes frame by signed travel, and a fall holds its last rolling frame unless it is in the thrown state. Fireball and Firefox art is 10 × 12 with different upper shapes and eyes. Their bottom-center anchor is the shared enemy feet point. Blue flame values communicate hammer vulnerability. |
| Hammer and pickups | Pickups are centered on their authored points. The hammer head uses the live attack rectangle, with edges rounded only for drawing. Mario's hand sprites and the pixel handle follow the detected pose and facing. The remaining pickups use 8 × 8 frames with separate colors and shapes for the hat, purse, and parasol. |
| Oil, devices, and gaps | Oil flames use the configured lethal box when supplied and a decorative rim flame on other stages. 12 × 7 cement tubs use supported feet. The elevator top and rivet bridge draw at the live collision surface. The ladder rails stop at the currently reachable height. Spring compression follows the live bounce phase and retirement pose. |

## Timing, resources, and layering

The annotated arcade hammer updater counts 512 updates and uses an eight-update swing phase. The default now matches those counts at 60 Hz. The length of the power-up remains about 8.53 seconds. The pose-boundary tolerance prevents roundoff from shifting an attack by a tick. Walking and ladder poses use the existing traveled-state clocks. Mario's death uses a reaction, discrete quarter turns, then the collapsed pose during the existing one-shot death lifecycle. Kong's escape alternates reaching poses on the coordinator's sequence clock. These frames can also be reused for an opening climb. Opening screen composition and state changes belong to the stage coordinator. [Arcade hammer updater](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#updateActiveHammer) · [Arcade hammer RAM notes](https://computerarcheology.com/Arcade/DonkeyKong/RAMUse.html) · [Arcade opening and height card reference](https://www.mobygames.com/game/574/donkey-kong/screenshots/arcade/651777/)

The palette grids remain in the relevant `src/gameplay/*Sprites.cpp` files. `PixelSprite.hpp` groups equal adjacent pixels into spans, mirrors poses, and rotates on the integer grid. Transparent dots stay unpainted. No sprite filenames, packed bitmaps, or external dependencies are needed. The Allegro canvas keeps its existing scoped lifetime and nearest-neighbor presentation. Small windows use fractional nearest-neighbor fit, which can vary pixel widths by one physical pixel. All physical placement is still in logical units.

The lab paints ladders and supports first, then stage objects, Kong, enemies, pickups, Pauline, and Mario. The hammer and short typed destruction effect are foreground draws. F3 normally adds guides over the world. Victory suppresses active hitbox drawings while the presentation moves actors using presentation-only anchors. The shared combat renderer keeps its combined entry point and also exposes separate object and foreground functions for coordinators that need the same ordering. Coordinates and progression remain with the level author.

## Review and provenance

F9 opens the developer sprite preview from any lab and pauses that lab without advancing its timers. P pauses the preview clock, Left and Right step it, and F3 draws preview anchors and hammer bounds. F9 returns to the lab. F3 in an active lab shows the collision geometry used by gameplay.

The added artwork was written for this repository using independently authored text grids and primitives. The user-supplied images and linked arcade material served as reference only. They are absent from the executable and asset tree. The phase adds no third-party visual files or license claims. Review the fixed arrays, the integer transform, and the hammer and character sequence clocks for the course demonstration.
