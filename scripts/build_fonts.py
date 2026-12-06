#!/usr/bin/env python3
"""
python scripts/build_fonts.py [--tools PATH] [--fonts-dir DIR] [--output-dir DIR] [--pack [PAK_PATH]]
"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from dataclasses import dataclass, field
from pathlib import Path

PRESERVED_DATA_FILES = frozenset({"Pix118Bold.txt", "_Pix118Bold.png"})

YELLOW_FILL_RGBA = (213 / 255, 159 / 255, 43 / 255, 1.0)
GREEN_INSET_FILL_RGBA = (0 / 255, 196 / 255, 0 / 255, 1.0)
BRIGHT_GREEN_INSET_FILL_RGBA = (1 / 255, 233 / 255, 1 / 255, 1.0)


@dataclass(frozen=True)
class FontSpec:
    ttf: str
    output_stem: str
    size: int
    args: tuple[str, ...] = ()
    main_color: tuple[float, float, float, float] | None = None


@dataclass(frozen=True)
class InsetGroupSpec:
    ttf: str
    base_stem: str
    size: int
    args: tuple[str, ...]
    highlight_alpha: float
    variants: tuple[tuple[str, tuple[float, float, float, float]], ...] = field(
        default_factory=tuple
    )


# Direct ResoddedTools builds.
DIRECT_FONTS: tuple[FontSpec, ...] = (
    # BrianneTod
    FontSpec("BrianneTod.ttf", "BrianneTod12", 12, ("--format", "alpha")),
    FontSpec("BrianneTod.ttf", "BrianneTod16", 16, ("--format", "alpha")),
    FontSpec(
        "BrianneTod.ttf",
        "BrianneTod32",
        32,
        ("--format", "alpha", "--outline", "1", "--line-spacing", "3"),
    ),
    FontSpec(
        "BrianneTod.ttf",
        "BrianneTod32Black",
        32,
        ("--format", "alpha", "--line-spacing", "3"),
    ),
    # DwarvenTodcraft (soft PopCap-style outer glow)
    FontSpec(
        "DwarvenTodcraft.ttf",
        "DwarvenTodcraft12",
        12,
        (
            "--format",
            "alpha",
            "--outline",
            "0.5",
            "--outline-blur",
            "0.85",
            "--outline-alpha",
            "0.45",
        ),
    ),
    FontSpec(
        "DwarvenTodcraft.ttf",
        "DwarvenTodcraft15",
        15,
        (
            "--format",
            "alpha",
            "--outline",
            "0.85",
            "--outline-blur",
            "1.0",
            "--outline-alpha",
            "0.50",
        ),
    ),
    FontSpec(
        "DwarvenTodcraft.ttf",
        "DwarvenTodcraft18",
        18,
        (
            "--format",
            "alpha",
            "--outline",
            "1.4",
            "--outline-blur",
            "0.85",
            "--outline-alpha",
            "0.90",
        ),
    ),
    FontSpec(
        "DwarvenTodcraft.ttf",
        "DwarvenTodcraft18Yellow",
        18,
        (
            "--format",
            "alpha",
            "--outline",
            "0.5",
            "--outline-blur",
            "0.85",
            "--outline-alpha",
            "0.35",
        ),
        main_color=YELLOW_FILL_RGBA,
    ),
    FontSpec(
        "DwarvenTodcraft.ttf",
        "DwarvenTodcraft24",
        24,
        (
            "--format",
            "alpha",
            "--outline",
            "0.85",
            "--outline-blur",
            "1.0",
            "--outline-alpha",
            "0.50",
        ),
    ),
    # HouseofTerror (HouseofTerror28 uses RGBA so FONT_IMAGE_HOUSEOFTERROR28 resolves HouseofTerror28.png)
    FontSpec(
        "HouseofTerror.ttf",
        "HouseofTerror16",
        16,
        ("--format", "alpha", "--outline", "2", "--line-spacing", "-11"),
    ),
    FontSpec(
        "HouseofTerror.ttf",
        "HouseofTerror20",
        20,
        ("--format", "alpha", "--outline", "2"),
    ),
    FontSpec(
        "HouseofTerror.ttf",
        "HouseofTerror28",
        28,
        ("--format", "rgba", "--outline", "2", "--shadow-x", "3", "--shadow-y", "3"),
    ),
    # Pico129
    FontSpec("Pico12.ttf", "Pico129", 9, ("--format", "alpha")),
)

# Carved-stone inset variants: crisp dark outline + top-left carved shadow + subtle bottom-right bevel highlight.
INSET_GROUPS: tuple[InsetGroupSpec, ...] = (
    InsetGroupSpec(
        ttf="DwarvenTodcraft.ttf",
        base_stem="DwarvenTodcraft18Inset",
        size=18,
        args=(
            "--format",
            "alpha",
            "--outline",
            "1.0",
            "--outline-alpha",
            "0.72",
            "--shadow-x",
            "-1",
            "--shadow-y",
            "-1",
        ),
        highlight_alpha=0.16,
        variants=(
            ("DwarvenTodcraft18GreenInset", GREEN_INSET_FILL_RGBA),
            ("DwarvenTodcraft18BrightGreenInset", BRIGHT_GREEN_INSET_FILL_RGBA),
        ),
    ),
    InsetGroupSpec(
        ttf="DwarvenTodcraft.ttf",
        base_stem="DwarvenTodcraft36Inset",
        size=36,
        args=(
            "--format",
            "alpha",
            "--outline",
            "1.25",
            "--outline-alpha",
            "0.72",
            "--shadow-x",
            "-1",
            "--shadow-y",
            "-1",
        ),
        highlight_alpha=0.16,
        variants=(
            ("DwarvenTodcraft36GreenInset", GREEN_INSET_FILL_RGBA),
            ("DwarvenTodcraft36BrightGreenInset", BRIGHT_GREEN_INSET_FILL_RGBA),
        ),
    ),
)


def run_font_build(
    tools_bin: Path,
    ttf_path: Path,
    out_base: Path,
    size: int,
    extra_args: tuple[str, ...],
) -> None:
    cmd = [
        str(tools_bin),
        "font",
        "build",
        str(ttf_path),
        str(out_base),
        "-s",
        str(size),
        *extra_args,
    ]
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError(
            f"Command failed ({res.returncode}): {' '.join(cmd)}\n{res.stderr.strip()}"
        )
    if res.stdout.strip():
        print(res.stdout.strip())


def apply_main_color_mult(
    desc_path: Path, rgba: tuple[float, float, float, float]
) -> None:
    text = desc_path.read_text(encoding="utf-8")
    r, g, b, a = rgba
    color_line = (
        f"LayerSetColorMult         Main ({r:.3f}, {g:.3f}, {b:.3f}, {a:.3f});\n"
    )
    if "\nSetDefaultPointSize" not in text:
        raise RuntimeError(f"Unexpected descriptor layout in {desc_path}")
    desc_path.write_text(
        text.replace(
            "\nSetDefaultPointSize", "\n" + color_line + "\nSetDefaultPointSize"
        ),
        encoding="utf-8",
    )


def build_continuum_pair(tools_bin: Path, fonts_dir: Path, output_dir: Path) -> None:
    """Build ContinuumBold14 and ContinuumBold14outback as aligned fill and tintable outline fonts."""
    with tempfile.TemporaryDirectory(prefix="resodded_cb14_") as tmp:
        tmp_dir = Path(tmp)
        run_font_build(
            tools_bin,
            fonts_dir / "ContinuumBold.ttf",
            tmp_dir / "ContinuumBold14",
            14,
            ("--format", "alpha", "--outline", "2", "--line-spacing", "-4"),
        )
        cb_txt = (tmp_dir / "ContinuumBold14.txt").read_text(encoding="utf-8")
        head, rest = cb_txt.split("CreateLayer               Outline;\n", 1)
        _, main_part = rest.split("CreateLayer               Main;\n", 1)

        (output_dir / "ContinuumBold14.txt").write_text(
            head + "CreateLayer               Main;\n" + main_part, encoding="utf-8"
        )
        outback_main = main_part.replace(
            "'ContinuumBold14'", "'ContinuumBold14outback'"
        )
        (output_dir / "ContinuumBold14outback.txt").write_text(
            head + "CreateLayer               Main;\n" + outback_main, encoding="utf-8"
        )
        shutil.copy2(
            tmp_dir / "_ContinuumBold14.png", output_dir / "_ContinuumBold14.png"
        )
        shutil.copy2(
            tmp_dir / "_ContinuumBold14Outline.png",
            output_dir / "_ContinuumBold14outback.png",
        )
        print(
            f"Wrote {output_dir / 'ContinuumBold14.txt'} + {output_dir / 'ContinuumBold14outback.txt'}"
        )


def build_inset_group(
    tools_bin: Path, fonts_dir: Path, output_dir: Path, group: InsetGroupSpec
) -> None:
    """Build a base inset atlas and emit 3-layer (Highlight + crisp Outline + colored Main) variants."""
    base_path = output_dir / group.base_stem
    run_font_build(tools_bin, fonts_dir / group.ttf, base_path, group.size, group.args)

    base_txt_path = output_dir / f"{group.base_stem}.txt"
    base_txt = base_txt_path.read_text(encoding="utf-8")
    head, rest = base_txt.split("CreateLayer               Outline;\n", 1)
    outline_body, main_rest = rest.split("CreateLayer               Main;\n", 1)

    # Subtle bottom-right white bevel highlight behind the dark outline (peeks out 1px past bottom-right edge).
    hl_body = outline_body.replace(" Outline ", " Highlight ")
    hl_body = re.sub(
        r"LayerSetColorMult\s+Highlight\s+[^\n]+;",
        f"LayerSetColorMult         Highlight (1.000, 1.000, 1.000, {group.highlight_alpha:.3f});",
        hl_body,
    )
    hl_body = hl_body.replace(
        "LayerSetBaseOrder         Highlight -1;\n",
        "LayerSetOffset            Highlight (1, 1);\nLayerSetBaseOrder         Highlight -2;\n",
    )

    for variant_stem, rgba in group.variants:
        r, g, b, a = rgba
        color_line = (
            f"LayerSetColorMult         Main ({r:.3f}, {g:.3f}, {b:.3f}, {a:.3f});\n"
        )
        main_tinted = main_rest.replace(
            "\nSetDefaultPointSize", "\n" + color_line + "\nSetDefaultPointSize"
        )
        out_text = (
            head
            + "CreateLayer               Highlight;\n"
            + hl_body
            + "CreateLayer               Outline;\n"
            + outline_body
            + "CreateLayer               Main;\n"
            + main_tinted
        )
        variant_path = output_dir / f"{variant_stem}.txt"
        variant_path.write_text(out_text, encoding="utf-8")
        print(f"Wrote {variant_path}")

    # Keep the shared base/outline PNGs referenced by the variant descriptors; remove unused base .txt.
    base_txt_path.unlink()


def verify_resources(resources_xml: Path, output_dir: Path) -> None:
    if not resources_xml.is_file():
        return
    root = ET.parse(resources_xml).getroot()
    data_files = {f.lower(): f for f in os.listdir(output_dir)}
    errors: list[str] = []
    font_count = 0

    for res in root.findall("Resources"):
        cur_path = ""
        for elem in res:
            if elem.tag == "SetDefaults":
                cur_path = elem.attrib.get("path", "")
            elif cur_path == "data":
                p = elem.attrib["path"]
                if elem.tag == "Image":
                    found = any(
                        (pref + p + ext).lower() in data_files
                        for pref in ("", "_")
                        for ext in (".png", ".gif", ".jpg", ".tga")
                    )
                    if not found:
                        errors.append(f"Missing Image: data/{p}")
                elif elem.tag == "Font":
                    font_count += 1
                    if p.lower() not in data_files:
                        errors.append(f"Missing Font: data/{p}")
                        continue
                    real_f = output_dir / data_files[p.lower()]
                    raw = real_f.read_bytes()
                    try:
                        txt = raw.decode("utf-8")
                    except UnicodeDecodeError:
                        txt = raw.decode("cp1252")
                    for img in re.findall(r"LayerSetImage\s+\w+\s+'([^']+)';", txt):
                        found = any(
                            (pref + img + ext).lower() in data_files
                            for pref in ("", "_")
                            for ext in (".png", ".gif", ".jpg", ".tga")
                        )
                        if not found:
                            errors.append(f"Missing layer image '{img}' in {real_f}")

    if errors:
        raise RuntimeError("Resource verification failed:\n  " + "\n  ".join(errors))
    print(f"Verified {font_count} font definitions against {resources_xml} (0 errors)")


def main() -> int:
    repo_root = Path(__file__).resolve().parent.parent

    parser = argparse.ArgumentParser(
        description="Bulk-generate ResoddedFramework game fonts from raw/fonts/."
    )
    parser.add_argument(
        "--tools",
        type=Path,
        default=repo_root / "Export" / "ResoddedTools",
        help="Path to ResoddedTools executable (default: Export/ResoddedTools)",
    )
    parser.add_argument(
        "--fonts-dir",
        type=Path,
        default=repo_root / "raw" / "fonts",
        help="Directory containing source TTF/OTF files (default: raw/fonts)",
    )
    parser.add_argument(
        "--output-dir",
        type=Path,
        default=repo_root / "assets" / "data",
        help="Output directory for generated font descriptors and PNGs (default: assets/data)",
    )
    parser.add_argument(
        "--no-clean",
        action="store_true",
        help="Do not delete existing generated files in --output-dir before rebuilding",
    )
    parser.add_argument(
        "--pack",
        nargs="?",
        const=str(repo_root / "Export" / "main.pak"),
        default=None,
        help="Also pack assets/ into main.pak (optional target path, default: Export/main.pak)",
    )
    args = parser.parse_args()

    tools_bin: Path = args.tools
    fonts_dir: Path = args.fonts_dir
    output_dir: Path = args.output_dir

    if not tools_bin.is_file():
        print(f"Error: ResoddedTools not found at '{tools_bin}'", file=sys.stderr)
        return 1
    if not fonts_dir.is_dir():
        print(f"Error: Fonts directory not found at '{fonts_dir}'", file=sys.stderr)
        return 1

    output_dir.mkdir(parents=True, exist_ok=True)
    if not args.no_clean:
        for entry in sorted(output_dir.iterdir()):
            if entry.is_file() and entry.name not in PRESERVED_DATA_FILES:
                entry.unlink()

    for spec in DIRECT_FONTS:
        run_font_build(
            tools_bin,
            fonts_dir / spec.ttf,
            output_dir / spec.output_stem,
            spec.size,
            spec.args,
        )
        if spec.main_color is not None:
            apply_main_color_mult(
                output_dir / f"{spec.output_stem}.txt", spec.main_color
            )

    build_continuum_pair(tools_bin, fonts_dir, output_dir)

    for group in INSET_GROUPS:
        build_inset_group(tools_bin, fonts_dir, output_dir, group)

    verify_resources(repo_root / "assets" / "properties" / "resources.xml", output_dir)

    if args.pack is not None:
        pak_path = Path(args.pack)
        cmd = [str(tools_bin), "pak", "pack", str(repo_root / "assets"), str(pak_path)]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode != 0:
            raise RuntimeError(
                f"PAK pack failed ({res.returncode}): {res.stderr.strip()}"
            )
        print(f"Packed {res.stdout.strip()} -> {pak_path}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
