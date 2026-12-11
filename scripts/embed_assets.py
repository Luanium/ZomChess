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
    # Numeric byte initializers avoid MSVC's string-literal size limit.
    # Preserve the UTF-8 content and the original leading newline.
    guide = b"\n" + (args.assets / "guide.txt").read_text(encoding="utf-8").encode("utf-8") + b"\0"
    (args.output / "embedded").mkdir(exist_ok=True)
    with (args.output / "embedded" / "guide_txt.h").open("w", encoding="ascii", newline="\n") as out:
        out.write("// Generated from assets/guide.txt.\n#pragma once\n")
        out.write("inline constexpr char EMBEDDED_GUIDE_TXT[] = {\n")
        for offset in range(0, len(guide), 16):
            out.write("    " + ", ".join(f"static_cast<char>(0x{byte:02x})" for byte in guide[offset:offset+16]) + ",\n")
        out.write("};\n")

    vi = (args.assets / "guide_vi.txt").read_bytes() + b"\0"
    with (args.output / "embedded" / "guide_txt.h").open("a", encoding="ascii") as out:
        out.write("inline constexpr char EMBEDDED_GUIDE_VI_TXT[] = {\n")
        for offset in range(0, len(vi), 16):
            out.write("    " + ", ".join(f"static_cast<char>(0x{byte:02x})" for byte in vi[offset:offset+16]) + ",\n")
        out.write("};\n")


if __name__ == "__main__":
    main()
