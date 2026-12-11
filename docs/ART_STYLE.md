# Procedural board art

The board is rendered using a code-generated, point-filtered texture atlas.
No PNGs, sprite sheets, asset editor, or gameplay RNG are needed. The atlas has
28 semantic sprite identifiers (84 base frames) plus 756 directional actor
frames (7 actors x 4 facings x 9 poses x 3 frames), packed into 512 x 432 RGBA
pixels (864 KiB of pixel storage, excluding driver metadata). It is created once
at startup and replaced only when changing styles.

## Switch the visual theme

Press **F6** in the game to cycle through the installed themes, without changing
the game state. Linux also supports setting the starting theme:

```sh
ZOMCHESS_ART_STYLE=wasteland ./build/ZomChess
ZOMCHESS_ART_STYLE=contrast ./build/ZomChess
```

Wasteland is the default dark tactical palette; Contrast uses brighter, more
saturated colors. The setting is visual only, does not persist in challenge
files, and returns to the default on restart unless an environment variable
selects a theme.

## Architecture

- `src/art/BoardArt.h`: semantic Sprite identifiers, 16 x 16 Canvas,
  Palette, Motion settings, Painter and ActorPainter callbacks and BoardArt interface.
- `src/art/ActorMotion.h`: four cardinal facings, nine semantic poses, per-actor
  movement/HP tracking, full-tile position interpolation, normalized action samples and parabolic throw curves.
- `src/art/PixelStyle.cpp`: pixel primitives, deterministic patterns, character
  silhouettes, terrain, icons, palette definitions and theme registry.
- `src/art/BoardArt.cpp`: atlas ownership and generation, point filtering,
  style-aware tile transition, actor/item motion, status accents and particles.
- `src/RaylibBoard.cpp`: reads current gameplay state and places art; retains
  the same tile geometry, visibility rules, attack targeting and state labels.
- Map editor, panel and guide reuse the same semantic sprites. Combat VFX reuse
  atlas projectiles and particle bursts alongside existing procedural effects.

## Add a theme

1. Define a new static-lifetime Palette and Style in a style implementation.
2. Reuse the current Painter to recolor existing shapes, or implement a new
   `void paint(Canvas&, Sprite, int frame, const Palette&)` callback. Use
   transparent pixels for actors/items and opaque pixels for terrain.
   To replace directional actor silhouettes, implement the separate
   `void paintActor(Canvas&, Sprite, Facing, Pose, int frame, const Palette&)`
   callback. The three action frames represent wind-up, contact/release and
   recovery; Step and Idle use their own frame cycles.
3. Tune the Motion parameters for animation cadence, bounce, melee lunge, humanStepSeconds, zombieStepSeconds and particle count.
   Animation uses render time only: never draw from or mutate the game's RNG.
4. Register the new static Style in the registry in PixelStyle.cpp. The same
   registry supplies startup lookup and the F6 cycle.
5. Run all regression tests (below); visually inspect readability at the
   40 x 40 screen tile size, dark cloud visibility, HP and status overlays,
   tool icons and map-editor previews.

## Action choreography

Actors retain the facing of their most recent movement or attack. Diagonal
actions use a cardinal profile and the exact eight-direction vector for visual
lunges and impacts. Existing melee and weapon FX now carry visual-only actor
and direction metadata; the renderer never guesses the attacker from the
current zombie turn index. The old pending-attack delay supplies anticipation.
Knife and zombie melee strikes have wind-up, contact and recovery poses; hit
reactions follow confirmed damage, while throw sprites spin along a parabola
with a shadow and short trails. Blocked throws retain the existing no-flight
behavior. No extra gameplay delays, RNG draws, damage, or save fields are added.

The current painter targets 16 x 16 pixels and three frames per sprite.
Changing the pixel resolution, frame count, or fundamentally different rendering
technology requires adapting the atlas and presentation layer, not game rules.
The HUD and existing weather/combat primitives have some shared presentation
logic outside the theme palette. Do not expose hidden loot types: board drops
always use the Mystery sprite; concrete icons are used for known items and guide
examples.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ZomChess zomchess_regression zomchess_art_regression -j4
ctest --test-dir build --output-on-failure
```

### Walking and collision motion

ActorTrack interpolates the entire grid position using smoothstep and retargets from the current visible position on rapid consecutive steps. Board coordinates, HP, stamina, shadows and status indicators follow that position. Existing wind, ice and warp presentation take precedence over walking. The per-zombie scent memory exposes a presentation-only wall-bump cue; it does not add a gameplay timer. Walking duration is configured by the style's Motion settings (0.24 s Human, 0.18 s zombie by default).


### Pickup reveals and carried equipment

The core emits `LootPickupFX` on successful pickup; the cue records the
actor, item type, pickup tile, amount and presentation timing. The board
renderer draws the active style's semantic loot sprite, a rising label and
a short particle burst. Multiple crates collected by one actor reveal
sequentially without blocking its movement. A reveal follows the
interpolated actor position or uses its pickup tile when the actor is gone.
Dark-cloud masking still applies.

Clever gear markers read current ammo/charge counts instead of maintaining
a second visual inventory. Pistol, Shotgun, Grenade, Molotov, Mine and Warp
sprites use the same style atlas as the rest of the board. Potion and junk
reveals are temporary. Timing and sizing are in GameConstants::Presentation.
