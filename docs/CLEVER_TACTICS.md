# Clever weapon tactics

`src/CleverTactics.cpp` scores the eight directional choices for each
available weapon. If nothing exceeds the configurable minimum utility,
the normal scent-following action runs. A guaranteed lethal melee strike
takes priority. Selection itself never consumes gameplay RNG; actual
weapon effects retain their existing random outcome rules.

The existing world model treats the Human's bearing/range as inferred
from scent. This policy adds a minimum local scent concentration and
uses actual board geometry for conservative ballistic checks. It is an
approximation, not a fully simulated blind perception model or global
path planner.

- Pistol: inspect the first obstruction or living target along the ray;
  use distance-dependent hit probability, and optionally shoot a useful
  mine. Do not waste a round at an intervening ally or wall.
- Shotgun: use the same cone footprint in selection and execution.
  Account for the Human's collision damage and allied targets, including
  avoidable blast risk from mines.
- Grenade: enumerate possible throw lengths, score likely blast damage
  with water/wall attenuation and self/ally penalties, and discount
  delayed detonation. Avoid an immediate self-detonation and excessive
  probability of lethal self-damage.
- Molotov: evaluate random throw lengths and the first actor hit; account
  for water, fire and frozen Human. Prefer useful direct hits over misses.
- Mine: place toward a plausible approach when the Human is nearby and
  the resulting blast would not immediately kill the planter. Remember
  own mine positions and avoid stepping onto an active known mine.
- Warp Bolt: use only when the endpoint is the Human and expected utility
  justifies self-damage. Shared execution swaps the same tile contents,
  emits actor-attributed FX and applies deferred rift damage.

This is a heuristic, not perfect prediction of the player's next move.
Friendly fire and failed attacks remain possible; scarce items can be
held for several turns while the zombie searches. All scoring parameters
are in GameConstants::Zombies. The engine's damage, fuse, ammo and
movement budgets remain the source of truth.

Functional checks: `./build/zomchess_regression --clever-tactics` and
`./build/zomchess_regression --visual-cues`.
