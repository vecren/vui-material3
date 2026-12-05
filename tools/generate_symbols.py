#!/usr/bin/env python3
import argparse
import hashlib
import io
import json
import re
import shutil
import subprocess
import sys
import tomllib
from functools import cache
from pathlib import Path
from tempfile import TemporaryDirectory
from urllib.parse import quote
from urllib.request import urlopen

REVISION = "10ecc14790612ca8fd164e3f4ffe9c16fc50d5b7"
CODEPOINTS_SHA256 = "a7404d9e5a1b63f496cf05ace45d386075886b5a7f123fba9f29527cb6006fde"
FONT_SHA256 = {
    "outlined": "f7837ba8573d9a7a74931618ced8307bc81f96d49af296bf6c8052c772ed5282",
    "rounded": "7e74e36533ccee12c2b81e75bfcf3ccf123d3bb7e7e46d65d94445f23db0c97c",
    "sharp": "1fd72f99ec1f44ec461c74f99341c1dcfa8c140d7087a2902e747d4ee01e379b",
}
FIXED_AXES = {"opsz": 24, "wght": 400, "GRAD": 0}
VIEWPORT = 24
F2DOT14_STEP = 1 / 16384
IDENTIFIER = r"[A-Za-z][A-Za-z0-9_]*"
MODULE_NAME = rf"{IDENTIFIER}(?:\.{IDENTIFIER})*(?::{IDENTIFIER}(?:\.{IDENTIFIER})*)?"
NAMESPACE_NAME = rf"{IDENTIFIER}(?:::{IDENTIFIER})*"
CPP_KEYWORDS = frozenset("""
    alignas alignof and and_eq asm auto bitand bitor bool break case catch char char8_t char16_t char32_t
    class compl concept const const_cast consteval constexpr constinit continue co_await co_return co_yield
    decltype default delete do double dynamic_cast else enum explicit export extern false float for friend
    goto if inline int long mutable namespace new noexcept not not_eq nullptr operator or or_eq private
    protected public register reinterpret_cast requires return short signed sizeof static static_assert static_cast
    struct switch template this thread_local throw true try typedef typeid typename union unsigned using virtual
    void volatile wchar_t while xor xor_eq
""".split())


def pinned_input(path, expected, family):
    contents = path.read_bytes()
    if hashlib.sha256(contents).hexdigest() != expected:
        raise ValueError(f"{path} is not the pinned Material Symbols {family.title()} input at {REVISION}")
    return contents


def download_source(destination, family, extension):
    stem = f"MaterialSymbols{family.title()}[FILL,GRAD,opsz,wght]"
    name = f"{stem}.{extension}"
    url = f"https://raw.githubusercontent.com/google/material-design-icons/{REVISION}/variablefont/{quote(name)}"
    path = destination / name
    with urlopen(url, timeout=60) as source, path.open("wb") as output:
        shutil.copyfileobj(source, output)
    return path


def read_manifest(data):
    manifest = tomllib.loads(data.decode("utf-8"))
    if set(manifest) - {"module", "namespace", "icons", "family", "animated_fill", "filled"}:
        raise ValueError("expected module, namespace, icons and optional family, animated_fill or filled")
    module = manifest.get("module")
    namespace = manifest.get("namespace")
    icons = manifest.get("icons")
    family = manifest.get("family", "outlined")
    if not isinstance(module, str) or not re.fullmatch(MODULE_NAME, module):
        raise ValueError("invalid C++ module name")
    if not isinstance(namespace, str) or not re.fullmatch(NAMESPACE_NAME, namespace):
        raise ValueError("invalid C++ namespace")
    if not isinstance(family, str) or family not in FONT_SHA256:
        raise ValueError("family must be outlined, rounded or sharp")
    if not isinstance(icons, list) or not icons or not all(
        isinstance(name, str) and re.fullmatch(r"[a-z0-9_]+", name) for name in icons
    ):
        raise ValueError("icons must be a nonempty list of Material Symbols names")
    if len(icons) != len(set(icons)):
        raise ValueError("duplicate icon in target manifest")
    def variants(key):
        names = manifest.get(key, [])
        if not isinstance(names, list) or not all(isinstance(name, str) and name in icons for name in names):
            raise ValueError(f"{key} must list names present in icons")
        if len(names) != len(set(names)):
            raise ValueError(f"duplicate {key} icon in target manifest")
        return set(names)
    animated, filled = variants("animated_fill"), variants("filled")
    if animated & filled:
        raise ValueError("animated_fill and filled must not list the same icon")
    return module, namespace, family, sorted(icons), animated, filled


def cpp_name(name):
    if not re.fullmatch(IDENTIFIER, name) or name in CPP_KEYWORDS:
        return f"icon_{name}"
    return name


def gsub_breaks(font):
    variations = font["GSUB"].table.FeatureVariations if "GSUB" in font else None
    if variations is None:
        return [0, 1]
    axes = [axis.axisTag for axis in font["fvar"].axes]
    fixed = font.normalizeLocation(FIXED_AXES)
    stops = {0, 1}
    for record in variations.FeatureVariationRecord:
        fill_ranges = []
        fixed_match = True
        for condition in record.ConditionSet.ConditionTable:
            if condition.Format != 1:
                raise ValueError("unsupported GSUB variation condition")
            axis = axes[condition.AxisIndex]
            lower, upper = condition.FilterRangeMinValue, condition.FilterRangeMaxValue
            if axis == "FILL":
                fill_ranges.append((lower, upper))
            elif not lower <= fixed[axis] <= upper:
                fixed_match = False
        if fixed_match:
            for lower, upper in fill_ranges:
                stops.add(max(0, min(1, lower)))
                stops.add(max(0, min(1, upper)))
    return sorted(stops)


def substitution_starts(candidates, shape):
    # Locate the shaper's discrete switch on a finer grid than the font condition.
    grid = 1 << 24
    radius = int(F2DOT14_STEP * grid)
    starts = {0, 1}
    for candidate in candidates:
        center = round(candidate * grid)
        left, right = max(0, center - radius), min(grid, center + radius)
        initial = shape(left / grid)
        if initial == shape(right / grid):
            continue
        while right - left > 1:
            middle = (left + right) // 2
            if shape(middle / grid) == initial:
                left = middle
            else:
                right = middle
        starts.add(right / grid)
    return sorted(starts)


def glyph_breaks(font, glyph):
    if font["glyf"][glyph].isComposite():
        raise ValueError(f"animated composite glyph {glyph} is unsupported")
    return {
        position
        for variation in font["gvar"].variations[glyph]
        for position in variation.axes.get("FILL", ())
        if 0 < position < 1
    }


def glyph_names(hb_shape, font_file, codepoints, fill):
    axes = ",".join(f"{axis}={value}" for axis, value in dict(FIXED_AXES, FILL=fill).items())
    result = subprocess.run(
        [hb_shape, "--output-format=json", "--no-positions", "--no-clusters", "--text-file=-",
         f"--variations={axes}", str(font_file.resolve())],
        input="".join(f"{chr(codepoint)}\n" for codepoint in codepoints),
        capture_output=True,
        encoding="utf-8",
        timeout=30,
    )
    if result.returncode:
        raise ValueError(f"hb-shape failed at FILL={fill}: {result.stderr.strip()}")
    shaped = [json.loads(line) for line in result.stdout.splitlines()]
    if len(shaped) != len(codepoints) or any(len(line) != 1 or line[0]["g"] == ".notdef" for line in shaped):
        raise ValueError(f"expected one glyph for every icon at FILL={fill}")
    return [line[0]["g"] for line in shaped]


def glyph_outline(glyphs, glyph, scale, base_pen):
    class OutlinePen(base_pen):
        def __init__(self, glyphs):
            super().__init__(glyphs)
            self.commands = []

        def command(self, verb, *points):
            self.commands.append((verb, tuple((x * scale, VIEWPORT - y * scale) for x, y in points)))

        def _moveTo(self, end):
            self.command("Move", end)

        def _lineTo(self, end):
            self.command("Line", end)

        def _qCurveToOne(self, control, end):
            self.command("Quadratic", end, control)

        def _curveToOne(self, first, second, end):
            self.command("Cubic", end, first, second)

        def _closePath(self):
            self.command("Close")

        def _endPath(self):
            raise ValueError("open font contour is unsupported")

    pen = OutlinePen(glyphs)
    glyphs[glyph].draw(pen)
    if not pen.commands:
        raise ValueError(f"empty outline for glyph {glyph}")
    return tuple(pen.commands)


def extract_paths(font, hb_shape, font_file, names, animated, filled, codepoints, base_pen):
    fill_axis = next(axis for axis in font["fvar"].axes if axis.axisTag == "FILL")
    avar = font["avar"].segments["FILL"] if "avar" in font else {}
    if (fill_axis.minValue, fill_axis.defaultValue, fill_axis.maxValue) != (0, 0, 1) or any(
        source != target for source, target in avar.items()
    ):
        raise ValueError("expected a linear FILL axis from 0 to 1")
    scale = VIEWPORT / font["head"].unitsPerEm

    @cache
    def shape(fill):
        return glyph_names(hb_shape, font_file, codepoints, fill)

    stops = substitution_starts(gsub_breaks(font), shape) if animated else [0, 1]

    @cache
    def outline(glyph, fill):
        glyphs = font.getGlyphSet(location=dict(FIXED_AXES, FILL=fill))
        return glyph_outline(glyphs, glyph, scale, base_pen)

    def segment(name, glyph, start, end):
        source, target = outline(glyph, start), outline(glyph, end)
        for fraction in (0.25, 0.5, 0.75):
            sample = outline(glyph, start + (end - start) * fraction)
            if not linear_sample(source, target, sample, fraction):
                raise ValueError(f"{name}: incompatible or nonlinear outline at FILL {start:g}–{end:g}")
        return start, source, () if source == target else target

    paths = {}
    for index, name in enumerate(names):
        if name not in animated:
            source = outline(shape(0)[index], 0)
            paths[name] = [(0, source, ())]
            if name in filled:
                target = outline(shape(1)[index], 1)
                if target != source:
                    paths[name].append((1, target, ()))
            continue
        branches = [(0, shape(0)[index])]
        for start, end in zip(stops, stops[1:]):
            glyph = shape((start + end) / 2)[index]
            if shape(start)[index] != glyph:
                raise ValueError(f"{name}: unexpected glyph switch at FILL={start:g}")
            if glyph != branches[-1][1]:
                branches.append((start, glyph))
        last = shape(1)[index]
        if last != branches[-1][1]:
            branches.append((1, last))
        segments = []
        for branch, (start, glyph) in enumerate(branches):
            end = branches[branch + 1][0] if branch + 1 < len(branches) else 1
            breaks = [start, *sorted(value for value in glyph_breaks(font, glyph) if start < value < end), end]
            segments.extend(segment(name, glyph, a, b) for a, b in zip(breaks, breaks[1:]))
        paths[name] = segments
    return paths


def linear_sample(source, target, sample, fraction):
    if len(source) != len(target) or len(source) != len(sample):
        return False
    for (verb, a), (last_verb, b), (sample_verb, points) in zip(source, target, sample):
        if verb != last_verb or verb != sample_verb or len(a) != len(b) or len(a) != len(points):
            return False
        for p, q, point in zip(a, b, points):
            for x, y, actual in zip(p, q, point):
                if abs(x + fraction * (y - x) - actual) > 1e-8:
                    return False
    return True


def number(value):
    if value == 0:
        return "0"
    return format(value, ".15g")


def command_literal(command):
    verb, points = command
    parts = [f"PathVerb::{verb}"]
    parts.extend("{" + ", ".join(number(value) for value in point) + "}" for point in points)
    return "    {" + ", ".join(parts) + "},"


def render_sources(module, namespace, paths, manifest_data, family):
    manifest_hash = hashlib.sha256(manifest_data.replace(b"\r\n", b"\n")).hexdigest()
    banner = f"""// Generated by tools/generate_symbols.py from Google Material Symbols {family.title()}.
// Source revision {REVISION}, Apache-2.0.
// Manifest SHA-256 {manifest_hash}.
// clang-format off
"""
    declarations = "\n".join(f"auto {cpp_name(name)}() -> VectorIcon;" for name in paths)
    interface = f"""{banner}export module {module};
import vui.material3;

using vui::material3::VectorIcon;

export namespace {namespace} {{
{declarations}
}}
"""
    owner, sep, part = module.partition(":")
    partition_import = f"import :{part};\n" if sep else ""
    arrays = []
    definitions = []
    for name, segments in paths.items():
        symbol = cpp_name(name)
        entries = []
        unique = {}
        for start, source, target in segments:
            for commands in (source, target):
                if commands and commands not in unique:
                    variable = f"{symbol}_path_{len(unique)}"
                    unique[commands] = variable
                    arrays.extend([f"constexpr PathCommand {variable}[]{{",
                                   *(command_literal(command) for command in commands), "};", ""])
            target_slice = f"view({unique[target]})" if target else "{}"
            entries.append(f"    {{{start!r}, view({unique[source]}), {target_slice}}},")
        arrays.extend([f"constexpr IconPathSegment {symbol}_segments[]{{", *entries, "};", ""])
        definitions.append(f"auto {symbol}() -> VectorIcon {{ return {{::view({symbol}_segments)}}; }}")
    implementation = f"""{banner}module {owner};
{partition_import}import vui.material3;

using rstd::size_t;
using rstd::slice;
using vui::PathCommand;
using vui::PathVerb;
using vui::material3::IconPathSegment;
using vui::material3::VectorIcon;

namespace {{
template <class T, size_t N>
constexpr auto view(const T (&value)[N]) -> slice<T> {{
    return slice<T>::from_array(value);
}}

{chr(10).join(arrays)}}} // namespace

namespace {namespace} {{
{chr(10).join(definitions)}
}} // namespace {namespace}
"""
    return interface.encode(), implementation.encode()


def publish(path, data, check):
    if check:
        if path.read_bytes() != data:
            raise ValueError(f"{path} does not match the target manifest and pinned font")
    else:
        path.write_bytes(data)


def main():
    parser = argparse.ArgumentParser(description="Generate target-owned C++ Material Symbols paths.")
    parser.add_argument("manifest", type=Path, help="target icon manifest; outputs are written beside it")
    parser.add_argument("font", nargs="?", type=Path, help="local variable font for the manifest family")
    parser.add_argument("codepoints", nargs="?", type=Path, help="local matching upstream .codepoints file")
    parser.add_argument("--check", action="store_true", help="verify both generated C++ files")
    args = parser.parse_args()

    if (args.font is None) != (args.codepoints is None):
        parser.error("provide both font and codepoints or omit both to download the pinned source")
    if args.manifest.suffix != ".toml":
        raise ValueError("expected a .toml target manifest")
    manifest_data = args.manifest.read_bytes()
    module, namespace, family, names, animated, filled = read_manifest(manifest_data)
    if len({cpp_name(name) for name in names}) != len(names):
        raise ValueError("icon names collide as C++ identifiers")
    hb_shape = shutil.which("hb-shape")
    if not hb_shape:
        raise ValueError("generation requires the HarfBuzz hb-shape executable")
    try:
        from fontTools.pens.basePen import BasePen
        from fontTools.ttLib import TTFont
    except ImportError as error:
        raise ValueError("generation requires FontTools 4.61.1") from error

    with TemporaryDirectory(prefix="material-symbols-") as temporary:
        directory = Path(temporary)
        font_path = args.font or download_source(directory, family, "ttf")
        codepoints_path = args.codepoints or download_source(directory, family, "codepoints")
        source = pinned_input(font_path, FONT_SHA256[family], family)
        table = pinned_input(codepoints_path, CODEPOINTS_SHA256, family).decode("utf-8")
        mapping = {name: int(code, 16) for name, code in (line.split() for line in table.splitlines())}
        if unknown := set(names) - mapping.keys():
            raise ValueError(f"unknown Material Symbols names: {', '.join(sorted(unknown))}")
        with TTFont(io.BytesIO(source)) as font:
            paths = extract_paths(font, hb_shape, font_path, names, animated, filled,
                                  [mapping[name] for name in names], BasePen)
    interface, implementation = render_sources(module, namespace, paths, manifest_data, family)
    publish(args.manifest.with_suffix(".cppm"), interface, args.check)
    publish(args.manifest.with_suffix(".cpp"), implementation, args.check)
    print(f"{args.manifest}: {len(paths)} icons, {len(interface) + len(implementation)} C++ source bytes")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.TimeoutExpired) as error:
        print(f"generate_symbols: {error}", file=sys.stderr)
        sys.exit(1)
