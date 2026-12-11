# ZomChess

**TACTICAL SURVIVAL / EVERY MOVE MATTERS**

A turn-based, post-apocalyptic tactical game. You are alone, surrounded by blind infected that hunt by scent. Ammunition is scarce, the weather is hostile, and every action counts.

[Play on itch.io](https://luanium.itch.io/zomchess) · [Download releases](https://github.com/Luanium/ZomChess/releases) · [Changelog](changelog.md) · [Game manual](assets/guide.txt)

![ZomChess v4.0.0 — tactical battlefield](assets/screenshots/In-game.png)

## The operation

Eliminate every infected before the turn limit, or survive successive waves in Survival Mode. Each round consists of Human, Zombie and Environment phases. Spend stamina to move, fight or set traps; unused stamina can fuel reflex defense. There is no undo.

- Six infected types with distinct abilities; Clever infected scavenge and aim imperfectly by scent.
- Knife, pistol, shotgun, grenades, Molotovs, mines, Ice Pick and Warp Bolt.
- Throw scent decoys, enable automatic Reflex Stab, or request risky air support.
- Dynamic terrain, seven weather events and probabilistic forecasts.
- Five editable difficulty presets, visual map editor and interactive training.
- Share exact battlefield snapshots (.zom), including current actors, terrain, supplies and hazards. Future weather is rerolled.
- Turn summaries, Battle History and two pixel-art palettes.

## Deployment

![ZomChess v4.0.0 — operation hub and difficulty presets](assets/screenshots/Main%20menu.png)

Choose a preset, adjust the settings, then select **Launch Game**. New players should start with **Interactive Tutorial**.

Linux native build (C++20, CMake, Python 3, Raylib and system graphics/audio dependencies):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ZomChess -j4
./build/ZomChess
```

Raylib defaults to `$HOME/raylib`; override `RAYLIB_ROOT` if needed. Native releases embed media; see [native packaging](docs/NATIVE_RELEASES.md). The web version and other native targets are maintained in source; release availability varies.

## Development

[Art and palettes](docs/ART_STYLE.md) · [Balance tooling](docs/BALANCING.md) · [Tutorial design](docs/TUTORIAL.md)

```sh
./build/ZomChess --bot 100 42 all build/balance_results.csv
```

The heuristic bot is a diagnostic tool, not a human win-rate predictor.

## Tiếng Việt

ZomChess là game chiến thuật theo lượt trong thế giới hậu tận thế. Zombie mù săn mồi bằng mùi; người chơi phải quản lý thể lực, đạn dược, địa hình và thời tiết. Chọn một trong năm mức độ khó, chỉnh thông số rồi nhấn Launch Game. Có tutorial tương tác, chế độ sinh tồn, trình sửa bản đồ và chia sẻ trạng thái trận đấu qua file .zom.

## Credits & license

Created by Phan Anh Luan. Inspired by the childhood paper game played with Trần Thanh Sang.

Music by [Kevin MacLeod](https://incompetech.com/music/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/): Ancient Rite, Impending Boom, Discovery Hit, The Ice Giants.

Source and game: [GNU AGPL v3](LICENSE).
