# Balance tuning

Edit **src/GameConstants.h**, then rebuild the Linux executable. This file is
the central place for gameplay balance and bot policy, not an external
runtime settings file. Preset and custom challenge configuration still use
the existing GameConfig and .zom format.

| Namespace | Purpose |
| --- | --- |
| Difficulty / SliderBounds | Starting health, ammunition, zombie counts, weather weights, terrain ratios, limits |
| MapGen / Defaults | Terrain clustering, spawn constraints, default configuration, stamina regeneration |
| Weapons | Damage, action costs, range, accuracy, throw distances, fuse, blast, recoil |
| Zombies / Logic | Health, movement, melee, special abilities, collision and infection |
| TerrainPenalties / Ice | Move cost, burning and ice slide rules |
| Loot / Defaults | Cumulative per-mille drop thresholds and pickup amounts |
| Scent | Diffusion, wall transmission, obstacle exploration |
| Environment | Rain, lightning, heatwave, blizzard and forecast accuracy |
| Timing / Presentation | Event durations, movement animation, ambient weather and log settings |
| Bot | Batch limits and heuristic policy weights |

The loot thresholds are cumulative out of ROLL_SCALE (1000); the remaining
tail after MINE_END is Warp Bolt. They must be nondecreasing. Blast damage
and radius are shared across mines and ordinary grenade explosions; the
Exploder uses its smaller configured radius. Frozen zombies thaw when the
ice melts, not after a configured turn countdown. The old unused constants
for these rules are deliberately removed rather than exposed as false knobs.

Artwork geometry, palettes, UI layout, tutorial fixtures and structural
algorithm invariants remain in their corresponding modules. Some descriptive
manual/log text contains default values and should be reviewed when changing
a balance setting. Test modified ranges and timings before release.

## Repeatable automated gameplay

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ZomChess -j4
./build/ZomChess --bot 100 42 all build/balance_results.csv
```

Arguments: games per difficulty, initial unsigned seed, difficulty
(easy/medium/hard/unfair/all), CSV path. Omitted arguments default to 100,
42, all, balance_results.csv. Each difficulty uses the same seed series.
CSV files are overwritten at the specified path. Keep a separate file for
each balance revision. Example:

```sh
./build/ZomChess --bot 500 1000 medium build/medium_before.csv
# Edit GameConstants.h and rebuild.
./build/ZomChess --bot 500 1000 medium build/medium_after.csv
```

Rows record difficulty, seed, win/death/timeout/aborted, turns, HP, initial
zombies, kills, forecasts and correct forecasts, and action counts by type.
The console also prints aggregate win rate, mean turns, HP and kills.

The heuristic bot weighs danger, enemy proximity, ammo, loot, terrain,
predicted throw outcomes, and the public weather forecast. It uses the same
GameState board-action API, actual random combat outcomes and phase logic.
It never reads the reserved future weather or mystery loot type for decisions.
It limits targeting of hidden enemies in dark clouds, but has direct access to
board geometry and legal actions; it does not model human perception or
mistakes exactly. It currently supports quick difficulty presets only, not
arbitrary imported challenges or survival waves. It is not a trained model,
and its win rate is not a prediction of human win rates.

Use fixed seeds and policy weights for before/after comparisons. Vary seeds,
test with humans, and adjust gameplay constants based on multiple metrics.
An aborted match is a safety-limit failure, not a loss; investigate it before
using the sample. No FPS, RAM or executable-size measurements are involved.

## Forecast contract

The actual next event is drawn from the existing weather weights at match
initialization and at the end of the current environment phase. The forecast reports that event with
FORECAST_ACCURACY probability, otherwise a different enabled event sampled
from the remaining weights. When only one event is enabled, that event is
certain. The actual event is consumed, not rerolled, on the next environment
phase. The extra random draws change seeded turn sequences compared with
older builds. Persistent atmosphere is presentation-only.

## Functional checks

```sh
cmake --build build --target zomchess_regression zomchess_art_regression -j4
ctest --test-dir build --output-on-failure
```


## Clever weapon policy

The `Zombies::CLEVER_*` constants control minimum detectable scent,
attack utility threshold, melee preference, damage/risk weights, delayed
grenade discount, acceptable fatal throw risk, and approach-mine placement.
The policy evaluates the existing combat geometry and estimates outcomes
without rolling RNG. Tune these weights against automated and human
playtests; a higher utility threshold generally conserves more ammunition.
The initial forecast and tactical policy change seeded gameplay outcomes,
so previous batch results are not directly comparable to a new run without
re-running the baseline.
