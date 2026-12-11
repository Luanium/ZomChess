# 🧟 ZomChess: A Light 2D Turn-Based Tactical Game

![ZomChess Banner](assets/screenshots/Splashscreen.png)
---

## 📖 Language | Ngôn Ngữ
- [English](#-english-version)
- [Tiếng Việt](#-phiên-bản-tiếng-việt)

---

# 🇬🇧 English Version

* **🏪 Play immediately on itch.io platform:** Nothing to install. Play directly at [itch.io](https://luanium.itch.io/zomchess).

* **🌐 Download the web-based version [`ZomChess_web.zip`](https://github.com/Luanium/ZomChess/releases):** Run on all popular operating systems (Windows, Linux, MacOS), no internet required, only Python3 is needed.

* **🐧 Download the Linux executable version [`ZomChess`](https://github.com/Luanium/ZomChess/releases):** For Linux only, self-contained, nothing else needed.

## 🌌 Battle Context

Post-apocalypse. You are the sole surviving operative trapped and surrounded in a complex terrain infested with mutated entities. No retreat, no reinforcements. The only thing standing between you and death is limited ammunition, a sharp mind, and the ability to calculate every move on the battlefield with precision.

---

## 🎯 Ultimate Objective

* **Survive or Annihilate:** Clear all Zombies from the map before the turn limit.
* **Defeat Condition:** Your character runs out of health (`HP = 0`) or fails to complete the mission within the allotted turns.

---

## 🎮 Turn-Based Gameplay Mechanics

The battlefield operates on a clear three-phase alternating system:

### 1. Human Turn Phase
Each turn, you receive a random amount of stamina. You can perform actions as long as you have enough stamina: move across terrain, attack with weapons or tools, set traps, or end your turn deliberately. **There is no undo — plan before you act.**

### 2. Zombie Animation Phase
After you end your turn, all Zombies hunt for you. They sense your position and close in to scratch or bite.

### 3. Environment Phase
The environment is on nobody's side. Storms, blizzards, lightning, heatwaves, and darkness all play out on their own terms — and they will change the situation.

---

## ⚔️ Arsenal & Combat Capabilities

Your character is heavily armed but resources are extremely limited. Your arsenal includes close-range melee, standard and spread-shot firearms, thrown explosives, fire, traps, and a spatial tool that swaps two map tiles — including the one you're standing on, which means instant death if you aim wrong.

---

## ☣️ Mutated Zombie Types

Six distinct enemy archetypes, each demanding a different approach. Some are fast. Some explode on death. Some drain your HP to heal themselves. Some spread disease that costs you turns. Some pick up weapons from fallen bodies and turn them against you. Some multiply by corrupting the loot around them.

---

## 🌟 Standout Features

* **⚡ Quick Play:** Four pre-set difficulty levels — **Easy**, **Medium**, **Hard**, and **Unfair** — for instant action at any skill level.

* **🛠️ Visual Map Editor:** Draw terrain tile by tile, place zombie spawns, set the human starting position, and configure every match parameter through a fully graphical interface.

  ![Map Editor](assets/screenshots/Map%20editor.png)

* **📥 Challenge File Sharing (.zom):** Export your custom map as a `.zom` file and send it to a friend. They import it, play the exact same scenario, and report back. Same map, same conditions — pure tactics decide who survives. Share with the community and see who can clear what you built.

  ![Import screen](assets/screenshots/Import.png)

* **📖 In-Game Guide:** A full reference guide is accessible at any time during play — no need to leave the game to look something up.

  ![Game guides](assets/screenshots/Game%20guides.png)

* **🛡️ Smart Spawn Shield:** Optional safe zone around your starting position to prevent unfair early-game zombie clustering.

* **🪖 Survival Mode:** Without any reinforcement or supply, how many waves of Zombies can you stand before falling?

---

## 🎮 Screenshots

![Main Menu](assets/screenshots/Main%20menu.png)

![In-game](assets/screenshots/In-game.png)

---
## 🎵 Credits

### Soundtrack
All music by Kevin MacLeod ([Incompetech](https://incompetech.com/music/)), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

| Track | Title |
| :--- | :--- |
| Menu Theme | Ancient Rite |
| Battle Theme | Impending Boom |
| Victory Theme | Discovery Hit |
| Defeat Theme | The Ice Giants |

### Inspiration
The original idea traces back to my friend, Trần Thanh Sang, who played the on-paper version with me in our childhood. With the help of modern tools, I developed and digitalized the gameplay to recall part of those memories. That's the reason ZomChess exists.

---
## 📄 License

This project is licensed under the AGPL-v3.0 — see the [LICENSE](LICENSE) file for details.

---

# 🇻🇳 Phiên Bản Tiếng Việt

* **🏪 Chơi ngay trên nền tảng itch.io:** Không cần cài đặt. Chơi trực tiếp trên [itch.io](https://luanium.itch.io/zomchess).

* **🌐 Tải bản chạy trên trình duyệt [`ZomChess_web.zip`](https://github.com/Luanium/ZomChess/releases):** Chạy được trên các hệ điều hành phổ biến (Windows, Linux, MacOS), không cần internet, chỉ cần có Python3.

* **🐧 Tải bản Linux executable [`ZomChess`](https://github.com/Luanium/ZomChess/releases):** Thiết kế riêng cho Linux, không cần cài gì thêm.

## 🌌 Bối Cảnh Trận Đánh

Hậu tận thế. Bạn là đặc nhiệm sống sót duy nhất bị vây hãm trong một khu vực địa hình phức tạp đầy rẫy thực thể biến dị. Không có đường lui, không có tiếp viện. Thứ duy nhất ngăn cách bạn và cái chết là lượng đạn dược giới hạn, cái đầu lạnh và khả năng tính toán chuẩn xác từng bước đi trên chiến trường.

---

## 🎯 Mục Tiêu Tối Thượng

* **Sống sót hoặc Tiêu diệt:** Quét sạch toàn bộ Zombie trên bản đồ trước khi hết lượt.
* **Điều kiện Thua cuộc:** Nhân vật cạn kiệt sinh lực (`HP ≤ 0`) hoặc không hoàn thành nhiệm vụ trong số lượt quy định.

---

## 🎮 Cơ Chế Gameplay Theo Lượt

Chiến trường hoạt động theo cơ chế ba pha luân phiên rõ ràng:

### 1. Pha của Con Người
Mỗi lượt, bạn nhận được một lượng thể lực ngẫu nhiên. Bạn có thể di chuyển, tấn công, đặt bẫy, sử dụng công cụ — miễn là còn đủ Stamina. **Không có tính năng hoàn tác — hãy tính toán trước khi hành động.**

### 2. Pha của Zombie
Sau khi bạn kết thúc lượt, các Zombie bắt đầu di chuyển về phía bạn. Chúng cảm nhận vị trí của bạn và tiếp cận để cắn hoặc cào.

### 3. Pha của Môi Trường
Môi trường không đứng về phe nào. Bão, băng giá, sét, nắng hạn, bóng tối — tất cả diễn ra theo quy luật riêng và sẽ thay đổi tình thế chiến trường.

---

## ⚔️ Kho Vũ Khí & Khả Năng Tác Chiến

Nhân vật được trang bị tận răng nhưng tài nguyên vô cùng hữu hạn. Kho vũ khí bao gồm cận chiến, súng bắn thẳng và tản rộng, vũ khí ném, bẫy lửa, mìn và một công cụ hoán đổi hai ô bản đồ với nhau — kể cả ô bạn đang đứng, nghĩa là nếu ngắm sai là chết ngay lập tức.

---

## ☣️ Các Chủng Loại Zombie Biến Dị

Sáu loại kẻ địch với đặc điểm riêng biệt, mỗi loại đòi hỏi một cách tiếp cận khác nhau. Có loại di chuyển nhanh, có loại phát nổ khi chết, có loại hút máu bạn để hồi máu bản thân, có loại lây bệnh làm giảm số lượt của bạn, có loại nhặt vũ khí từ xác rơi và dùng lại chống bạn, có loại biến loot xung quanh thành thêm đồng loại.

---

## 🌟 Tính Năng Đặc Sắc

* **⚡ Trận Đấu Nhanh:** Bốn mức độ khó có sẵn — **Easy**, **Medium**, **Hard** và **Unfair** — để vào game ngay không cần cấu hình.

* **🛠️ Trình Biên Tập Bản Đồ Trực Quan:** Vẽ địa hình từng ô, đặt vị trí xuất hiện của Zombie, thiết lập điểm xuất phát của nhân vật và cấu hình toàn bộ thông số trận đấu qua giao diện đồ họa.

  ![Map Editor](assets/screenshots/Map%20editor.png)

* **📥 Hệ Thống Chia Sẻ Thử Thách (.zom):** Xuất bản đồ tự chế thành file `.zom` và gửi cho bạn bè. Họ nhập vào, chơi đúng kịch bản bạn đã tạo, rồi so sánh kết quả. Cùng bản đồ, cùng điều kiện — thuần túy chiến thuật quyết định ai sống sót. Chia sẻ với cộng đồng để xem ai vượt được thứ bạn xây dựng.

  ![Import screen](assets/screenshots/Import.png)

* **📖 Hướng Dẫn Trong Game:** Tài liệu tham chiếu đầy đủ có thể truy cập bất kỳ lúc nào trong khi chơi — không cần thoát game để tra cứu.

  ![Game guides](assets/screenshots/Game%20guides.png)

* **🛡️ Vùng Bảo Hiểm:** Tùy chọn tạo vùng an toàn quanh vị trí xuất phát, ngăn Zombie sinh ra quá gần ngay từ đầu trận.

* **🪖 Chế độ Sinh tồn:** Bạn sẽ trụ được bao nhiêu màn liên tục trước khi ngã xuống nếu không được tiếp chữa trị và tiếp tế đạn dược?

---

## 🎮 Ảnh Chụp Màn Hình

![Main Menu](assets/screenshots/Main%20menu.png)

![In-game](assets/screenshots/In-game.png)

---
## 🎵 Ghi Công

### Nhạc Nền
Tất cả bản nhạc của Kevin MacLeod ([Incompetech](https://incompetech.com/music/)), theo giấy phép [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

| Track | Tên Bài |
| :--- | :--- |
| Menu Theme | Ancient Rite |
| Battle Theme | Impending Boom |
| Victory Theme | Discovery Hit |
| Defeat Theme | The Ice Giants |

### Ý Tưởng Game
Ý tưởng ban đầu xuất phát từ bạn tôi, Trần Thanh Sang, người đã cùng tôi chơi phiên bản trên giấy của trò này trong thời thơ ấu. Với sự hỗ trợ của các công cụ hiện đại, tôi đã phát triển và số hóa gameplay để ôn lại một phần ký ức đó. Đó là lý do ZomChess ra đời.

---

## 📄 Giấy Phép

Dự án này được cấp phép theo AGPL-v3.0 — xem tệp [LICENSE](LICENSE) để biết chi tiết.

## Architecture and development

The active application uses a C++20 gameplay core and a Raylib frontend.

- `src/GameState*.cpp`: state/setup, challenge I/O, environment, combat, weapons, zombie turns, frame updates, hazards and loot.
- `src/RaylibApp.*`: application lifecycle, input and scene orchestration.
- `src/Raylib{MainMenu,MapEditor,Playing,Board,Effects,Panel,Overlays,Splash,UiSupport}.cpp`: scene and rendering responsibilities.
- `src/art/`: procedural board sprite atlas, style registry, palettes and animation; see [ART_STYLE.md](docs/ART_STYLE.md).
- `src/RaylibAudioManager.cpp`: on-demand music and sound effect resource management.
- `scripts/embed_assets.py`: generate read-only embedded assets from canonical files in `assets/` into the build tree.
- `legacy/sfml/`: inactive historical frontend, excluded from current builds.
- `tests/`: deterministic headless gameplay regression against original commit `832ade8`.

### Linux release

Requires CMake 3.14+, a C++20 compiler, Python 3, Raylib and Linux graphics/audio dependencies. Raylib defaults to `$HOME/raylib`; override `RAYLIB_ROOT` if needed.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ZomChess -j4
./build/ZomChess
```

The release executable embeds its required media. IPO/LTO and symbol stripping are enabled when supported; disable with `-DZOMCHESS_RELEASE_IPO=OFF` or `-DZOMCHESS_RELEASE_STRIP=OFF` when debugging.

### Functional regression

```sh
cmake --build build --target zomchess_regression zomchess_art_regression -j4
ctest --test-dir build --output-on-failure
```

The regression suite preserves isolated legacy weapon, weather, challenge and hazard snapshots and verifies the updated initialization, scent, Clever tactics and forecast-dependent turn snapshots, including RNG state. Targeted scent-navigation tests cover wall collisions, detours, reopened routes and movement constraints. This is not exhaustive UI or cross-platform testing. Web source remains available, but this maintenance release was built and verified on Linux only.

### Procedural gameboard visuals

The board, actors, items and terrain use code-generated pixel art. Press **F6** to cycle between Wasteland and Contrast without changing gameplay. Select the startup style with `ZOMCHESS_ART_STYLE=contrast ./build/ZomChess`. See [the art-style extension guide](docs/ART_STYLE.md) for adding new palettes, painters and motion settings. Unidentified loot remains hidden until pickup.

Directional actor art now tracks the last movement or attack direction and uses semantic Step, Bite, Scratch, Knife, Grenade, Molotov, Shoot and Hit poses. Melee lunges and thrown projectiles use procedural motion curves, without changing damage, RNG or turn timing. See [ART_STYLE.md](docs/ART_STYLE.md) for the actor-painter interface.

### Blind zombie scent navigation

Zombies follow local scent concentrations rather than a global route planner. A lossy four-neighbor diffusion field models airflow with greatly reduced transmission through walls; it is refreshed after source or wall changes. Each zombie remembers walls it has bumped into and its own exploration history, so it can spend a movement attempt on an unfamiliar wall and later try other directions, including temporary detours away from the scent. Movement budgets, terrain effects and special abilities retain their existing rules. Full-cell visual interpolation is separate from logical movement.

### Interactive tutorial

Select **Interactive Tutorial** from the main menu. Ten isolated lessons introduce the blind infected, movement, stamina, loot, combat, weapons, terrain, Warp Bolt, scent shielding, weather and the six enemy types. Actual game actions unlock each next lesson; Retry and Exit are available. The scent lesson includes a training-only concentration overlay. Tutorial scenarios use fixed seeds and restore the previous menu configuration, Survival option and RNG on exit. See [training design](docs/TUTORIAL.md).


### Balance tuning and automated play

All principal gameplay balance parameters live in [src/GameConstants.h](src/GameConstants.h).
See [docs/BALANCING.md](docs/BALANCING.md) for the namespace guide and repeatable batch-play workflow.

```sh
./build/ZomChess --bot 100 42 all build/balance_results.csv
```

This runs 100 complete games per difficulty with seeds 42–141, using the same
gameplay core and player action validation as the interactive game. The bot
writes per-match results to CSV and prints a summary by difficulty. No display
or audio device is needed. The bot is a heuristic test policy, not a model of
human win rates.

### Weather forecast and atmosphere

At match initialization and at the end of each enabled environment phase, a
forecast for the next phase appears in the action panel and log. It is correct with probability 90% when
multiple events are enabled; a single enabled event is certain. The actual
next weather is sampled in advance with the existing configured probabilities.
Rain, wind, heatwave and blizzard atmosphere persist visually until the next
environment phase, without repeating hazards or blocking subsequent actions.


### Loot reveals and Clever zombie tactics

Actual Human and Clever pickups emit nonblocking, actor-attached pixel-art
reveals. Unknown or frozen crates do not reveal their contents until
retrieved. Clever shows each remaining equipment type and a held attachment
when idle or walking; consumables and exhausted ammunition do not leave
persistent markers. The shared core records pickup events without using RNG.

Clever weapon decisions live in `src/CleverTactics.{h,cpp}`. The policy uses
the existing scent-derived target approximation, evaluates eight directions
and their ballistic consequences, compares expected damage and safety with
moving or attacking in melee, and avoids wasting ammo at an unsuitable
target. The shared Warp Bolt execution now supports Clever. See
[docs/CLEVER_TACTICS.md](docs/CLEVER_TACTICS.md).

## Native builds and releases

Local Linux (unchanged, using the existing ~/raylib archive):

```sh
./build_and_test.sh native-build
./build/ZomChess
```

GitHub Actions **Native portable builds** builds Linux x86-64, Windows x64,
and universal macOS (Intel + Apple Silicon) on pushes to main, pull requests
and manual dispatch. CI builds pinned Raylib from source; no local cross
toolchain is required. Download the three archives from the workflow run.
Tags beginning with v upload the archives to a GitHub Release (new releases
are drafts for review). Linux needs compatible system graphics/audio libraries;
macOS uses ad-hoc signing, not Apple notarization. Windows uses static MSVC
runtime. See docs/NATIVE_RELEASES.md.
