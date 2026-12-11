"""Package native CI builds; keep Unix executable modes in archives."""
import pathlib
import plistlib
import shutil
import subprocess
import sys
import tarfile
import zipfile

root = pathlib.Path(__file__).resolve().parents[1]
platform = sys.argv[1]
build = root / "build-ci"
dist = root / "dist"
dist.mkdir(exist_ok=True)
stage = build / "package" / platform
if stage.exists():
    shutil.rmtree(stage)
stage.mkdir(parents=True)
shutil.copy2(root / "LICENSE", stage)
shutil.copy2(root / "assets/guide.txt", stage / "Game Manual.txt")
name = "ZomChess-" + platform
if platform == "windows-x86_64":
    shutil.copy2(build / "Release/ZomChess.exe", stage)
    with zipfile.ZipFile(dist / (name + ".zip"), "w", zipfile.ZIP_DEFLATED) as z:
        for p in stage.iterdir():
            z.write(p, p.name)
elif platform == "macos-universal":
    app = stage / "ZomChess.app"
    contents = app / "Contents"
    executable = contents / "MacOS/ZomChess"
    executable.parent.mkdir(parents=True)
    shutil.copy2(build / "ZomChess", executable)
    with (contents / "Info.plist").open("wb") as f:
        plistlib.dump({"CFBundleExecutable": "ZomChess", "CFBundleIdentifier": "io.github.luanium.zomchess",
                       "CFBundleName": "ZomChess", "CFBundlePackageType": "APPL",
                       "CFBundleVersion": "1", "CFBundleShortVersionString": "1.0",
                       "LSMinimumSystemVersion": "12.0", "NSHighResolutionCapable": True}, f)
    subprocess.run(["lipo", str(executable), "-verify_arch", "x86_64", "arm64"], check=True)
    subprocess.run(["codesign", "--force", "--sign", "-", str(app)], check=True)
    subprocess.run(["ditto", "-c", "-k", "--keepParent", str(stage), str(dist / (name + ".zip"))], check=True)
elif platform == "linux-x86_64":
    shutil.copy2(build / "ZomChess", stage)
    with tarfile.open(dist / (name + ".tar.gz"), "w:gz") as t:
        t.add(stage, arcname="ZomChess")
else:
    raise SystemExit("Unknown platform: " + platform)
