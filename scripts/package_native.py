"""Stage one directly downloadable file per native platform."""
import pathlib
import plistlib
import shutil
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parents[1]
platform = sys.argv[1]
build = root / "build-ci"
dist = root / "dist"
dist.mkdir(exist_ok=True)
stage = build / "package" / platform
if stage.exists():
    shutil.rmtree(stage)
stage.mkdir(parents=True)
if platform == "windows-x86_64":
    shutil.copy2(build / "Release/ZomChess.exe", dist / "ZomChess.exe")
elif platform == "macos-universal":
    app = stage / "ZomChess.app"
    contents = app / "Contents"
    executable = contents / "MacOS/ZomChess"
    executable.parent.mkdir(parents=True)
    shutil.copy2(build / "ZomChess", executable)
    resources = contents / "Resources"
    resources.mkdir()
    shutil.copy2(root / "assets/icons/zomchess.icns", resources / "zomchess.icns")
    with (contents / "Info.plist").open("wb") as f:
        plistlib.dump({"CFBundleExecutable": "ZomChess", "CFBundleIdentifier": "io.github.luanium.zomchess",
                       "CFBundleName": "ZomChess", "CFBundleIconFile": "zomchess.icns", "CFBundlePackageType": "APPL",
                       "CFBundleVersion": "1", "CFBundleShortVersionString": "1.0",
                       "LSMinimumSystemVersion": "12.0", "NSHighResolutionCapable": True}, f)
    subprocess.run(["lipo", str(executable), "-verify_arch", "x86_64", "arm64"], check=True)
    subprocess.run(["codesign", "--force", "--sign", "-", str(app)], check=True)
    subprocess.run(["hdiutil", "create", "-ov", "-volname", "ZomChess",
                    "-srcfolder", str(stage), "-format", "UDRO",
                    str(dist / "ZomChess-macos.dmg")], check=True)
elif platform == "linux-x86_64":
    shutil.copy2(build / "ZomChess", dist / "ZomChess")
else:
    raise SystemExit("Unknown platform: " + platform)
