<p align="center">
  <img src="assets/icons/zomchess.png" alt="ZomChess game icon" width="200" height="200">
</p>

<h1 align="center">ZomChess</h1>

**TACTICAL SURVIVAL / EVERY MOVE MATTERS**

A turn-based, post-apocalyptic tactical game. You are alone, surrounded by blind infected that hunt by scent. Ammunition is scarce, the weather is hostile, and every action counts.

[Play on itch.io](https://luanium.itch.io/zomchess) · [Download releases](https://github.com/Luanium/ZomChess/releases) · [Changelog](changelog.md) · [English manual](assets/guide.txt) · [Hướng dẫn tiếng Việt](assets/guide_vi.txt)

![ZomChess v4.0.0 — tactical battlefield](assets/screenshots/In-game.png)

[English](#english) · [Tiếng Việt](#tiếng-việt)

## English

### The operation

Eliminate every infected before the turn limit, or survive successive waves in Survival Mode. Each round consists of Human, Zombie and Environment phases. Spend stamina to move, fight or set traps; unused stamina can fuel reflex defense. There is no undo.

- Six infected types with distinct abilities; Clever infected scavenge and aim imperfectly by scent.
- Knife, pistol, shotgun, grenades, Molotovs, mines, Ice Pick and Warp Bolt.
- Throw scent decoys, enable automatic Reflex Stab, or request risky air support.
- Dynamic terrain, seven weather events and probabilistic forecasts.
- Five editable difficulty presets, visual map editor and interactive training.
- Share exact battlefield snapshots (.zom), including current actors, terrain, supplies and hazards. Future weather is rerolled.
- Turn summaries, Battle History and two pixel-art palettes.
- English and Vietnamese interfaces and manuals; language preference is remembered.
- Persistent personal leaderboards, match history and 50 achievements with progress bars and a confirmed reset.

### Deployment

![ZomChess v4.0.0 — operation hub and difficulty presets](assets/screenshots/Main%20menu.png)

Choose Easy, Normal, Hard, Nightmare or Unfair, adjust the settings, then select **Launch Game**. New players should start with the 14-lesson **Interactive Tutorial**. Use EN / VI to change language.

Linux native build (C++20, CMake, Python 3, Raylib and system graphics/audio dependencies):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ZomChess -j4
./build/ZomChess
```

Raylib defaults to `$HOME/raylib`; override `RAYLIB_ROOT` if needed. Native releases embed media; see [native packaging](docs/NATIVE_RELEASES.md). The web version and other native targets are maintained in source; release availability varies.

### Development

[Art and palettes](docs/ART_STYLE.md) · [Balance tooling](docs/BALANCING.md) · [Tutorial design](docs/TUTORIAL.md)

```sh
./build/ZomChess --bot 100 42 all build/balance_results.csv
```

The heuristic bot is a diagnostic tool, not a human win-rate predictor.

### Credits & license

Created by Anh Luan PHAN (Phan Anh Luân). Inspired by the childhood paper game played with Trần Thanh Sang.

Music by [Kevin MacLeod](https://incompetech.com/music/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/): Ancient Rite, Impending Boom, Discovery Hit, The Ice Giants.

Source and game: [GNU AGPL v3](LICENSE).

---

## Tiếng Việt

**SINH TỒN CHIẾN THUẬT / MỖI BƯỚC ĐỀU QUAN TRỌNG**

Game chiến thuật theo lượt trong thế giới hậu tận thế. Bạn đơn độc giữa những zombie mù săn mồi bằng mùi. Đạn dược khan hiếm, thời tiết khắc nghiệt và mỗi hành động đều quan trọng.

[Chơi trên itch.io](https://luanium.itch.io/zomchess) · [Tải bản phát hành](https://github.com/Luanium/ZomChess/releases) · [Nhật ký cập nhật](changelog.md) · [Hướng dẫn tiếng Việt](assets/guide_vi.txt)

![ZomChess v4.0.0 — chiến trường](assets/screenshots/In-game.png)

### Nhiệm vụ

Tiêu diệt toàn bộ zombie trước khi hết lượt hoặc sống sót qua các đợt liên tiếp trong chế độ Sinh tồn. Mỗi vòng gồm lượt người chơi, lượt zombie và pha môi trường. Dùng thể lực để di chuyển, chiến đấu hoặc đặt bẫy; thể lực còn lại có thể dùng để đâm phản xạ. Không thể hoàn tác.

- Sáu loại zombie với khả năng riêng; Zombie khôn nhặt đồ và ngắm bắn không hoàn hảo dựa vào mùi.
- Dao, súng lục, súng săn, lựu đạn, bom xăng, mìn, rìu phá băng và đạn dịch chuyển.
- Ném mồi nhử, bật đâm phản xạ tự động hoặc gọi không kích đầy rủi ro.
- Địa hình biến đổi, bảy sự kiện thời tiết và dự báo có xác suất sai.
- Năm cấu hình độ khó có thể chỉnh sửa, trình sửa bản đồ trực quan và hướng dẫn tương tác.
- Chia sẻ trạng thái chiến trường qua .zom, gồm thực thể, địa hình, trang bị và hiểm họa hiện tại. Thời tiết tương lai được chọn lại.
- Tóm tắt lượt, lịch sử trận đấu và hai bảng màu pixel-art.
- Giao diện và hướng dẫn tiếng Anh, tiếng Việt; lựa chọn ngôn ngữ được ghi nhớ.
- Bảng xếp hạng cá nhân, lịch sử và 50 chiến tích có thanh tiến trình, lưu tự động và có chức năng xóa với xác nhận.

### Cài đặt và chơi

![ZomChess v4.0.0 — trung tâm điều hành và độ khó](assets/screenshots/Main%20menu.png)

Chọn Dễ, Thường, Khó, Ác mộng hoặc Bất công, chỉnh thông số rồi bắt đầu trận. Người mới nên học 14 bài hướng dẫn tương tác. Dùng nút EN / VI để đổi ngôn ngữ.

Biên dịch bản Linux (C++20, CMake, Python 3, Raylib và thư viện đồ họa/âm thanh hệ thống):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ZomChess -j4
./build/ZomChess
```

Raylib mặc định nằm tại `$HOME/raylib`; có thể đổi bằng `RAYLIB_ROOT`. Bản native nhúng tài nguyên đa phương tiện; xem [đóng gói native](docs/NATIVE_RELEASES.md). Bản Web và các nền tảng native khác được duy trì trong mã nguồn; khả năng tải phụ thuộc bản phát hành.

### Phát triển

[Đồ họa và bảng màu](docs/ART_STYLE.md) · [Công cụ cân bằng](docs/BALANCING.md) · [Thiết kế hướng dẫn](docs/TUTORIAL.md)

```sh
./build/ZomChess --bot 100 42 all build/balance_results.csv
```

Bot heuristic là công cụ chẩn đoán, không dự đoán tỷ lệ thắng của người chơi thật.

### Tác giả và giấy phép

Tác giả: Phan Anh Luân (Anh Luan PHAN). Lấy cảm hứng từ trò chơi trên giấy thời thơ ấu cùng Trần Thanh Sang.

Nhạc của [Kevin MacLeod](https://incompetech.com/music/) theo giấy phép [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/): Ancient Rite, Impending Boom, Discovery Hit, The Ice Giants.

Mã nguồn và game: [GNU AGPL v3](LICENSE).
