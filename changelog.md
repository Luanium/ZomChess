# v4.0.0 — 2026-12-11

- Increase HUD checkbox labels and in-game popup typography; size checkbox hit areas using localized text metrics.

- Enlarge the bilingual manual popup, increase body text to 19 px, wrap UTF-8 text by measured width, and synchronize scrolling with expanded content.

- Expand README into equivalent English/Vietnamese sections and synchronize both player manuals, including correctly formatted Survivor Records guidance.

- Final records audit: preserve imported Survival classification on retry, carry bait between waves, validate stored counters, and avoid success notifications on failed writes.

- Add bilingual confirmed reset of all Survivor Records, with immediate refresh and persistent clearing.

- Localize record difficulty labels and add 19 loot achievements (50 total), with backward-compatible record migration.

- Add persistent Survivor Records, separate personal leaderboards and match history, 31 bilingual achievements with progress bars, and new-record notifications.

- Localize the author credit and replace the junk pickup label with a worn sock sprite.

- Audit remaining interface labels and localize event categories; use longest-match dynamic translation to avoid partial substitutions.

- Standardize all six Vietnamese zombie names; rename Forest terrain to Grass (Cỏ) in UI and documentation, preserving existing .zom compatibility.

- Audit Vietnamese combat and environment messages, translate turn and multikill banners, and preserve dynamic numeric values.

- Expand Vietnamese map editor, results, file dialogs and checkbox rendering; add browser language preference and dynamic message translations.

- Extend Vietnamese localization to all tutorial lessons, startup journal and a Vietnamese gameplay guide; persist native language preference.

- Add end-of-match animation, journal epilogues and expanded results; introduce Vietnamese glyph support and initial Hub/HUD localization.

- Add a dedicated ice-slide and collision-stun tutorial lesson; remove version and credit text from both startup screens.

- Increase lightning extra-strike probability from 75% to 85%; reduce zombie hurt/death sample gain by 19%; replace repeating zombie ambience with distinct human-turn end/start cues; shorten the initial splash from 15 to 12 seconds and accelerate journal typing.

- Fix Windows MSVC C2026 by embedding the full UTF-8 manual as a null-terminated byte array instead of a large raw string literal.

- Simplify zombie phase cue to one short percussion note; increase zombie step interval from 0.35 to 0.42 seconds and pre-attack delay from 0.20 to 0.25 seconds for readability.

- Restore unchanged music volume across phases; replace the swept bass pulse with two short pitched percussion notes at reduced gain.

- Improve zombie turn indicator audibility: normalize pulse peak to 95%, use full playback gain, raise pitch and repeat more frequently; temporarily duck music by 12 dB during the zombie phase.

- Increase zombie turn pulse source amplitude from 0.24 to 0.85 and add upper harmonics for audibility on small speakers.

- Replace zombie vocal ambience with a distinct double bass-drum turn indicator; remove unused throat-clearing assets.

- Replace synthetic throat noises with two natural CC0 throat-clearing recordings; schedule individual quiet cues with random 3.5–6.5-second gaps rather than a continuous loop.

- Replace frightening recorded moans with sparse, short throat-clearing cues separated by several seconds of silence.

- Replace synthesized zombie ambience with embedded human-performed undead moans (AntumDeluge, CC0), slowed and level-matched.

- Raise zombie phase ambience gain from 70% to 100% of the SFX volume.

- Raise zombie ambience gain to 70%; remove obsolete audio generators, unused slider renderer and superseded Clever scoring constants.

- Fine-tune zombie audio: raise ambience gain from 35% to 45% and halve hurt/death sample amplitude.

- Update Credits with GNU AGPL v3 license and clickable GitHub repository link.
- Adjust Mine loot to 4% and Warp Bolt to 1%; other probabilities unchanged.

## Difficulty and training

- Five editable Quick Play presets (Easy, Normal, Hard, Nightmare, Unfair); Launch Game starts the reviewed configuration. Update batch bot modes.
- Add Bait, Reflex and Airstrike tutorial lessons; update field exercise, manual and concise bilingual README.
- Replace noisy zombie voices with low voiced animal-like growls.

## Exact challenge snapshots

- Place the Bait slider on its own full-width row below Mines.

- Add Bait starting inventory slider (0–5). Export generated maps and stable in-game Human-turn snapshots as .zom format 2, including terrain, actors, equipment, status, turn, mines, fire, loot, bait, grenade fuses and zombie memory. Import legacy configuration files; reroll future weather using saved probabilities.
- Add Export .zom in the control panel; native exports open a modal file browser for folder and filename selection.

## Presentation polish

- Replace buzzing zombie phase ambience with quiet unvoiced throat airflow, steady loudness and a 24-second texture; reduce gain to 35% of SFX volume.

- Slow zombie ambience to intermittent human-like raspy moans with breathing gaps; reduce ambience gain to 72% of SFX volume.

- Rework zombie growls with dry breath noise and broad throat resonances; raise phase ambience to full SFX volume.

- Replace pitched journal typing sounds with short mechanical keyboard clacks.

- Unify Hub custom settings with the in-game sprite atlas for terrain, weapons, zombie types and weather.

- Slow startup typing, alternate terminal commands and outputs, extend splash to 15 seconds, and add hesitant journal typing with keyboard SFX.

- Add sequential character-by-character terminal and survivor journal animations, with an unfinished final line and blinking cursor.

- Move startup radar to the right and add animated terminal on the left; world briefing now waits for input. Remove zombie footsteps, sustain shared crowd ambience throughout the zombie phase and redesign injury/death vocal synthesis.

- Replace the old splash with Tactical Outbreak, embedded ZC logo and animated radar; add a skippable post-apocalyptic world briefing before the Hub. Share the presentation between native and web source paths.

- Add synthesized zombie phase groans, shuffling footsteps, injury/death voices and revised Human boot footsteps; trigger voices on HP transitions.

- Use the exact ZomChess title in the Hub; move compact audio/palette toggles to the lower-right HUD and add prominent current-weather and forecast cards with pixel-art weather icons.

- Animate Human and Clever bait throws with a parabolic spinning projectile and activate scent on landing. Expand HUD spacing, action buttons, stats and legends to use the full panel height.

- Highlight turn, health and stamina; replace live log with turn summary and paused battle history; restyle modal panels and redraw action/status sprites.

- Add Bait, Airstrike and Reflex sprites, enlarge and align weather labels, and separate Status from Terrain. Clever zombies immediately throw collected bait in a random direction (1–6 tiles), activating normal scent; snapshots preserve their bait inventory.

- Replace undead knight icon with angular ZC monogram; default to Contrast board palette with in-game checkbox (F6 remains available). Restyle in-game command panel to match the Hub, with separated status, actions, legends and combat log.

- Redesign Hub with a muted tactical-survival palette, grouped quick-play and challenge controls, clearer custom setup sections and slider values, and modal/scroll input guards.

- Add embedded undead knight pixel-art window icon, optional Linux desktop launcher and Windows/macOS icon resources, angular branched blue-white lightning and swept-wing twin-tail fighter shadow.

## Human actions

- Add a 2.8-second aircraft shadow flyover and synthesized approaching/receding engine sound; aircraft follows the map-center-to-target line from the opposite edge, releases a visible falling bomb over the original aim tile, and exits beyond the target. Wind animates the bomb drifting two tiles (clamped at map edges) to the actual impact. Phase progression waits for the flyover.

- Rebalance loot: junk 40%, bait 5%, pistol 12%, stamina 10%, health 10%, shotgun 8%, grenade 6%, Molotov 4%, mine 4%, Warp Bolt 1%. Clever weapon aiming now uses noisy local scent and guessed range, not exact Human coordinates.

- Add bait loot (5%, replacing junk), thrown for one stamina in a chosen direction at random range 1–6; twice human scent until eaten or destroyed. Add air support and reflex toggle in a fourth action column.

## Standalone native distribution and consistent fonts

- Stage raw Linux and Windows executables and a read-only macOS DMG, without separate manual or license files. Use the embedded Noto Sans font on all platforms instead of Linux-only font paths.

## Native CI compatibility fixes

- Replace nonstandard C compound literals with standard C++ initialization for MSVC. Correct macOS universal architecture verification and update CI actions to Node 24 versions.

## Native release automation

- Add GitHub Actions native builds for Linux x86-64, Windows x64 and universal macOS, with pinned Raylib, downloadable archives and draft tagged releases. Preserve local Linux and Web build paths.

## First-turn forecast, loot reveals and Clever tactics — 2026-12-10

- Generate the first weather forecast during game initialization; retain the 90% accuracy rule and certain single-event configurations. Count the first resolved forecast in balance-bot statistics.
- Add nonblocking actor-attached loot reveals for Human and Clever, including all nine loot types, quantities/effects and sequential stacked pickups. Preserve unidentified and frozen loot until pickup.
- Render actual Clever equipment on the actor and item-specific badges for each remaining weapon type.
- Replace random Clever weapon selection with scent-gated utility scoring across eight directions. Evaluate firing lanes, shotgun cone, throw outcomes, blast safety, mine placement and melee preference; conserve ammo when a useful attack is unavailable.
- Support Clever Warp Bolt using the shared warp execution and retain its self-damage. Remember self-planted mines and avoid them while moving.
- Centralize new policy and presentation settings in GameConstants.h. Update the intentional forecast/tactics regression snapshots; leave unrelated standalone snapshots unchanged.
- Linux Release only.

## Balance tooling, persistent weather and forecast

- Consolidate gameplay tuning into GameConstants.h: difficulty presets, terrain and map generation, movement/stamina, combat, loot, zombie behavior, scent diffusion, weather, timings, ambient visuals and bot policy. Remove misleading duplicate/unused balance definitions and preserve active default values.
- Share validated board actions between player UI and the automated balance bot. Add headless batch mode to the Linux executable, with seeded repeated games, action counts, win/death/timeout statistics, forecast accuracy and per-match CSV.
- Retain rain, wind, heatwave and blizzard atmosphere until the next environment phase, in a nonblocking, clipped visual pass. Preserve the existing environment event resolution, lightning and dark-cloud visibility rules.
- Generate the next weather forecast after the current environment phase. Correct with 90% probability when multiple weather outcomes are possible; one enabled outcome is certain. Do not reroll the scheduled actual weather.
- Verify six functional test suites; update the nine weather-dependent turn snapshots only. Run 100 bot matches per difficulty without changing difficulty balance.
- Linux Release only.

## Wall-aware scent diffusion and interactive tutorial — 2026-12-09

- Replace the direct-distance scent estimate with a lossy airflow field. Walls attenuate diffusion, longer barriers improve shielding, and gaps or destroyed walls restore transmission.
- Zombies react to local scent concentrations while retaining obstacle and exploration memory; movement budgets and combat rules are unchanged.
- Add a dedicated interactive training campaign with ten guided scenarios, board/control highlights, real gameplay objectives, retry and exit. Training-only scent visualization illustrates wall shielding.
- Restore pre-tutorial configuration, Survival option and random state on exit. Reset transient FX at game initialization to prevent cross-lesson carryover.
- Add functional checks for diffusion attenuation, changing walls, detours and all ten lesson goals. Update scent-dependent turn snapshots only. Linux Release only.

## Smooth movement and blind zombie scent navigation — 2026-12-09

- Interpolate the full distance between tiles for Human and zombie movement, retaining continuous position during rapid successive actions. Keep HP, stamina, status and shadow attached to the actor. Interpolate the ice-slide path without changing its gameplay timing.
- Replace the old distance-weighted random movement with local scent pursuit, individual wall-contact memory and exploration history. An unfamiliar wall can consume a movement attempt; future attempts avoid learned walls and explore alternate routes.
- Add a brief visual bump cue for wall contact. Zombies can temporarily move away from the scent to get around obstacles, and can use a route if a remembered wall is destroyed.
- Preserve movement budgets, weapon rules, hazards, special abilities and challenge format. The intentional AI change can alter seeded turn outcomes; update only scent-dependent snapshots and add navigation tests.
- Linux Release only.

## Directional combat animation — 2026-12-09

- Generate separate front, back and left/right actor profiles, with distinct action poses and visual-only step movement.
- Add wind-up, contact and recovery for zombie bite/scratch and Human knife thrust; orient hit effects using the actual attacker and target direction.
- Animate grenade/molotov anticipation, release, spinning parabolic flight, shadow, trails and touchdown. Avoid showing a second grenade at the destination before it lands.
- Add ranged recoil and hit reactions; preserve existing damage, weapon rules, turn timing, RNG and challenge format.
- Extend the art style interface with ActorPainter and motion curves, retaining F6 theme switching. The atlas is generated once per style; no external art assets.
- Verify 114 gameplay snapshots, 168 base sprite frames, 1,512 directional actor frames and actor/target cue attribution. Linux Release only.

## Procedural gameboard visual rework — 2026-12-09

- Replace colored actor blocks with code-generated, three-frame Human and six zombie pixel sprites, with class-specific silhouettes and equipment/status cues.
- Add textured terrain, animated water and fire, mystery supply crates, grenade and mine sprites, weapon icons, guide examples and shared map-editor previews.
- Add pixel particles, projectile sprites, status effects, actor animation and target accents while preserving existing combat/environment FX timing.
- Introduce the modular BoardArt atlas, semantic sprite identifiers, style palette, painter and motion settings. F6 cycles Wasteland and Contrast; no new image files or external sprite assets.
- Preserve hidden loot, HP/stamina indicators, turn ownership and challenge format; 114 gameplay snapshots and procedural art regression pass. Linux Release only.

## Internal architecture and performance maintenance — 2026-12-09

- Split the gameplay core, per-frame updates, Raylib scenes, rendering and audio into responsibility-based translation units.
- Moved generated assets to the build directory; preserved original music/font bytes and archived the inactive SFML frontend.
- Load only the active music stream and synthesize effects on first use; release graphics and audio resources during shutdown. Reduce the splash font atlas to required glyphs.
- Optimize terrain storage, flood-fill traversal, loot/fire checks, bounded logging, transition rendering and temporary animation allocations.
- Enable Release IPO/LTO, dead-section elimination and symbol stripping when supported.
- Preserve gameplay rules, controls, difficulty values, random distributions and challenge serialization. All 114 deterministic snapshots match the pre-refactor commit 832ade8.
- Linux executable rebuilt; no Web or Windows release generated. UI and platform testing is not exhaustive.

# v3.1.1

## Logic:
- Fix: Grenades now detonate at the start of the thrower's next turn, whether thrown by Human or a `Clever Zombie`.

# v3.1.0

## Logic:
- Change: `Human` (and `Clever Zombie` carrying mines) can now place a mine not only on their own tile but also on any of the 8 surrounding tiles, subject to the following rules:
  - Target tile must not be `Wall` or `Ice`
  - Target tile must not be occupied by another entity
  - Target tile must not already have a mine
- If a mine is placed on a `Fire` tile it detonates immediately (same as before)
- `Clever Zombie` selects a random valid tile from all available options when planting a mine

## UI:
- Change: When `Human` selects the `Mine` weapon, instead of immediately planting at the current tile, the game now enters a placement-targeting mode
- Added pulsing amber/orange highlight overlay and border on all valid mine-placement tiles to guide the player's click
- The `Mine` button now lights up orange (active) while in targeting mode, consistent with other weapons
- The `Mine` button is disabled when no valid placement tile is available (e.g., all adjacent tiles are Wall/Ice or occupied)

# v3.0.2
- Bug fixes related to when `Clever Zombie` uses weapons and tools, now there will be the same effects as when `Human` uses those weapons and tools

# v3.0.1
- Some bug fixes and improvements
- Port to web-based version

# v3.0.0: Big update
- Move from ImGUI to Raylib for UI/UX
- Rework on UI/UX
- Many logic changes
- New Zombie type: `Corruptor`
- New tool: `Warp Bolt`
- Add Survival mode
- Improve functionalities of Export/Import game settings

# v2.6.0

## Logic:
- Fix bug: when `Zombie` is blown by `Strong Wind` and moved to a mine-planted tile but `Mine` is not triggered as expected

# v2.5.0

## Logic:
- Fix bug: `Fast Zombie` runs into `Water` tile in its second step while it should not be able
- Change: except `Fast Zombie`, now when a zombie moves into `Water`, it will not able to attack `Human` after moving in the same turn as usual. This is to compensate the disadvantage of `Human` when moving in `Water`

## UI:
- Fix bug: When `Human` is `Frozen`, the arrows for directional weapons are not displayed


# v2.4.0

## Logic:
- Fix: ice-sliding entity triggered `Mine` to detonate even though Human (who planted that `Mine`) not moving at all and still standing on the same tile
- Update: many `Loot`s now can be dropped on the same tile
- Fix: max HP of `Human` is now not fixed but can be increased when picking loot +HP 

## UI:
- Disable `Mine` button when there is already a `Mine` planted on the tile `Human` is standing
- Icon of loot now has a number to indicate the number of loots on that 
- `Burn` status now appears immediately when entity moving onto `Fire` no matter actively or passively


# v2.3.0

## Logic:
- Fix: `Zombie` in `Burn` now loses 1 HP right at the end of its own turn, not at the end of turns of all `Zombie`
- Fix: `Ice` tiles were not melted immediately when their adjacent tile turns into `Fire`

## UI:
- Now entities in `Burn`, `Fire` tiles and their adjacent tiles as well as things standing/lying on those tiles are also visible in `Dark Clouds` environment
- Add directional arrows for `Human` in `Dark Clouds`


# v2.2.1

## Logic:
- Fix bug in displaying the multikill banners


# v2.2.0

## Logic:
- `Clever Zombie` is now more clever in using the weapons it picked
- Fix: `Grenade` thrown by `Clever Zombie` explode immediately, now it waits until the beginning of the turn of that `Zombie` to explode

## UI:
- Remove the black square icon marking where a `Zombie` died
- Fix: `Human` icon is only a white square when there is `Clouds` without the others decorations
- Add highlights effects for multikills
- Add blinking border to `Zombie` icons when it is in its turn

## Setting:
- Now allow user to choose whether `Stamina` point every turn is fixed or given randomly (also saved as a setting in `.zom` file with values from 1 to 6 for if fixed and 0 if random)
- Reset the limits of scrollbars in Hub

# v2.1.0

## Logic:
- Fix bug: When `Explosing Zombie` detonates in `Water`, adjacent `Wall` is destroyed even though the area of effect of the explosion is only at the tile the zombie is standing
- Fix bug: Explosion now only destroys adjacent `Wall` tiles (assuming those `Wall` tiles is in the area of effect)
- Fix bug: Entity right after `Wall` still gets damage from explosion even though the `Wall` should block
- `Ice` tile right after `Wall` now will not melted into `Water` due to explosions

## UI:
- Fix: The number of available spawn tiles is now get updated when the player adjust the ratio of `Wall` tiles
- `Wall` at the far zone (radius = 2) of the explosion is now not displayed in the blast-cell animation, similarly for `Wall` not right in front of the shotgun direction


# v2.0.0

## New feature: Normal Zombies are no longer "normal", they are "clever" now. Change `Normal` to `Clever` throughout the game and codebase.
- `Clever Zombie` can now pick the loots when it steps on the tiles having the loots (except when the loots are frozen under `Ice` tiles)
- If the loot is extra HP, then HP of `Clever Zombie` increases by that amount (its HP indicator will increases). If the loot is restoring stamina, then it has another full turn right after the end of its current turn.
- If the loot is ammo of the weapons (`Pistol` bullet, `Shotgun` bullet, `Grenade`, `Molotov`, `Mine`), then `Clever Zombie` can use the corresponding weapons
- In every of its turn, `Clever Zombie` can only do one of the actions (randomly): doing nothing, or moving, or using one of the weapons. Of course it can also attack `Human` (bite or scratch) right before its turn end. 
- If `Clever Zombie` is in `Frozen` status, it just cannot move or plant `Mine` on `Ice` tile
- When `Clever Zombie` uses , it uses as if it was `Human` (i.e. same mechanisms), except that it chooses the direction randomly with higher probability for the direction that closest to the position of `Human`
- All the mechanisms of the weapons used by `Clever Zombie` are the same as if they are used by `Human`, the all entities may take damage
- Increase the activeness of `Zombie`

## Logic:
- Fix bug when planting `Mine` in a `Fire` tile but `Mine` does not explode
- Loot in `Fire` tile is now destroyed immediately

## UI:
- If a `Clever Zombie` holds weapon ammo, there will be a small black right-angle triangle at the top-right corner of its square icon to indicate. This indicator will disappear when it does not hold weapon ammo anymore

## SFX:
- New sound effects for events when `Zombie` dies, when `Human` and `Clever Zombie` pick useful loots.


# v1.4.0

## Logic:
- `Frozen` status is now permanent until the `Ice` tile melts into `Water` tile, or it is knocked back by shotgun or explosions, or it is striked by the lightning
- Zombies with `Frozen` status can now bite or scratch if `Human` stays adjacent to their tiles in their turns, they just are not able to move
- Lightning now can melt the `Ice` tile it strikes into `Water`
- Lightning now ignites the `Forest` tile it strikes, regardless there is entity staying on that tile or not
- Range of explosions on `Ice` tile is now the same as in `Dirt` or `Forest`
- Mines now will be deactivated when their tile freezes, reactivated when that tile thaws, and needs extra trigger to explode
- `Shotgun` is now not able to makes `Ice` into `Water`

## UI:
- Fix bug: some button of weapons is not deactivated when not usable


# v1.3.0

## Logic:
- Fix logic bug: when `Human` step on an `Ice` tile with frozen loot under it, `Human` no longer automatically uses `Ice Pick` to break the ice to get the loot, instead the player can choose to use `Ice Pick` or not
- Increase the accuracy of `Pistol` and its range
- New mechanisms for using `Mine`: `Mine` now can be triggered by shooting `Pistol` or `Shotgun` at it, or by `Lightning`, or by `Fire`, or by explosion

## UI:
- Fix the version info in the splash screen to display the correct version


# v1.2.0

## Logic:
- Entities now are resolved from `Frozen` status when pushed back by explosion or by `Shotgun`
- Fix a bug in explosion-blocking logic (some zombies standing in the area of effect of `Grenade` but not be affected)
- `Exploding` zombie drops `Loot` after it explodes to prevent its explosion destroys the `Loot` of itself
- `Windstorm` now makes the `Forest` tiles right after the `Fire` tiles (in the wind direction) become `Fire` tiles
- Now `Fire` doesn't spread after `Environment` phase to decelerate the spreading speed
- Now, `Fire` tiles do not cause extra damage to `Burned` entities, `Fire` tiles only make entities that are not `Burned` to be `Burned`
- Now, `Burned` status will not automatically resolved after 1 turn of that entity, but will last until it is extinguished by stepping on `Water` tile or there is `heavy rain`, entity will lose 1 HP at the end of its turn if it is still `Burned`
- Now only entities on `Fire` tiles will get `Burned`, entities adjacent to `Fire` tiles or tiles with `Burned` entities will not get `Burned`
- `Fire` tiles now also melt the diagonal `Ice` tiles to `Water` tiles, but `Fire` only spreads orthogonally as before

## UI:
- Fix `B = Burn` to `B = Burned` in legend

## Gameplay changes (partial)

- Carry unused stamina into random regeneration, capped at six; fixed-stamina mode unchanged. Health potion restores one HP. Add initial reflex stab implementation and toggle.
