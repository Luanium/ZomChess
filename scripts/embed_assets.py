#!/usr/bin/env python3
"""Generate read-only embedded asset definitions from canonical binary assets."""
import argparse
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--assets", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    source = args.output / "EmbeddedAssets.cpp"
    assets = {
        "menu_theme_ogg": "music/menu_theme_fixed.ogg",
        "battle_theme_ogg": "music/battle_theme_fixed.ogg",
        "victory_theme_ogg": "music/victory_theme.ogg",
        "defeat_theme_ogg": "music/defeat_theme_fixed.ogg",
        "font_noto_bold_ttf": "fonts/NotoSans-Bold.ttf",
        "zomchess_icon_png": "icons/zomchess.png",
    }
    with source.open("w", encoding="utf-8", newline="\n") as out:
        out.write('// Generated from canonical assets; do not edit.\n#include "EmbeddedAssets.h"\n')
        for symbol, relative in assets.items():
            data = (args.assets / relative).read_bytes()
            out.write(f"const unsigned int {symbol}_len = {len(data)};\n")
            out.write(f"const unsigned char {symbol}[] = {{\n")
            for offset in range(0, len(data), 16):
                out.write("    " + ", ".join(f"0x{byte:02x}" for byte in data[offset:offset+16]) + ",\n")
            out.write("};\n")
    guide = (args.assets / "guide.txt").read_text(encoding="utf-8")
    delimiter = "ZOMGUIDE"
    while f'){delimiter}"' in guide:
        delimiter += "_"
    (args.output / "embedded").mkdir(exist_ok=True)
    (args.output / "embedded" / "guide_txt.h").write_text(
        f'// Generated from assets/guide.txt.\n#pragma once\n'
        f'inline constexpr const char* EMBEDDED_GUIDE_TXT = R"{delimiter}(\n{guide}){delimiter}";\n',
        encoding="utf-8",
    )


if __name__ == "__main__":
    main()
