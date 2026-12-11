# Native release workflow

Local Linux: run ./build_and_test.sh native-build or configure build with
CMake Release and build target ZomChess. Existing ~/raylib remains the default.
For a fresh Linux machine, set -DZOMCHESS_FETCH_RAYLIB=ON to build pinned
Raylib from source instead. The web configuration is unchanged.

Push main or use Actions > Native portable builds > Run workflow.
Download the platform archives from the completed run. To prepare a release,
push a new v-prefixed Git tag. All three builds must succeed before release
assets are uploaded. New releases are drafts; review and publish manually.

Linux: extract tar.gz and run ZomChess. Built on Ubuntu 22.04; requires
compatible glibc and system graphics/audio libraries. Not an AppImage.
Windows: extract zip and run ZomChess.exe; no game installer.
macOS: extract zip and open ZomChess.app; macOS 12+ target, universal binary.
Ad-hoc signing is not Developer ID signing or notarization; Gatekeeper may
block downloaded apps. Test on real target systems before publishing.
