# Interactive tutorial

`src/Tutorial.{h,cpp}` owns the lesson definitions, scenario setup, goal
predicates and session configuration backup. `src/RaylibTutorial.cpp` owns
the guidance panel, input routing, highlighting and training-only scent
overlay. The normal gameplay engine executes movement, weapons, terrain,
weather and zombie turns. Tutorial progress is not persisted across launches.

The fourteen lesson sequence is Move, Loot, Knife, Guns, Explosives, Ice, IceSlide, Warp,
Scent, Weather, Bait, Reflex, Airstrike, Finish. New lessons reset the practice board, resources and
seed. A player may retry the current lesson without losing earlier lesson
progress, or exit and start a normal game with the previous configuration.
Next is enabled only after the actual lesson goal is satisfied.

Add a lesson by extending the Lesson enum, briefing/objective/hint array,
scenario switch and goal predicate; add relevant presentation highlights and
a functional test. Lesson text is English to match the current game UI.

## Scent field

The field is a deterministic approximation of lossy steady-state diffusion:
the Human cell is a fixed source, open edges transmit normally, and edges
touching a wall transmit 8% of the open-air flux. Cardinal flux avoids
diagonal leaks through sealed corners. Concentration decreases with travel
distance; a longer barrier reduces paths around its ends. The 8% value is a
gameplay design parameter, not a physical measurement.

Zombie choices use local concentrations plus their own wall and visit memory.
They do not follow a precomputed route. Unknown walls can still consume an
attempt, but future steps avoid them. The field is refreshed when the Human
position or wall mask changes. Wind does not currently advect the scent, and
the model has no temporal scent trail. Only training displays the field.

Run functional checks with `cmake --build build --target zomchess_regression
zomchess_art_regression -j4` followed by `ctest --test-dir build
--output-on-failure`.

## v4.0.0 additions
Lessons 11–13 introduce Bait, Reflex Stab and Airstrike using real controls. The final field exercise is lesson 14 and introduces Battle History, forecasts and snapshot export.

Lesson 7 uses a two-tile ice strip ending at a wall. The player retries the approach if the random slide does not occur, then observes the automatic end of the human turn after collision.
