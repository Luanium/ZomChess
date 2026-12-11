# Native release workflow

Local Linux: run ./build_and_test.sh native-build or configure build with
CMake Release and build target ZomChess. Existing ~/raylib remains the default.
For a fresh Linux machine, set -DZOMCHESS_FETCH_RAYLIB=ON to build pinned
Raylib from source instead. The web configuration is unchanged.

Push main or use Actions > Native portable builds > Run workflow.
Actions stores each standalone file as an artifact; GitHub may wrap artifact downloads in ZIP. For direct downloads use the tagged release. To prepare a release,
push a new v-prefixed Git tag. All three builds must succeed before release
assets are uploaded. New releases are drafts; review and publish manually.

Linux: download ZomChess, run chmod +x ZomChess, then ./ZomChess. Built on Ubuntu 22.04; requires
compatible glibc and system graphics/audio libraries. Not an AppImage.
Windows: download and run ZomChess.exe; no game installer.
macOS: mount ZomChess-macos.dmg and open or copy ZomChess.app; macOS 12+ target, universal binary.
Ad-hoc signing is not Developer ID signing or notarization; Gatekeeper may
block downloaded apps. Test on real target systems before publishing.

The manual is embedded in the game. License and corresponding source are available in the repository; release notes should link to the matching source and license. No separate manual or license file is staged.
