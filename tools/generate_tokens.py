#!/usr/bin/env python3
import argparse
import io
import re
import subprocess
import sys
import tarfile
from pathlib import Path

REVISION = "e9cefeab692746ffa28c63724c44955d1d28ff6e"
TOKEN_DIR = "compose/material3/material3/src/commonMain/kotlin/androidx/compose/material3/tokens"
OUTPUT = Path(__file__).resolve().parents[1] / "src/tokens"
ROLES = {
    "ColorSchemeKeyTokens": ("ColorRole", "ColorToken"),
    "ShapeKeyTokens": ("ShapeRole", "ShapeToken"),
    "TypographyKeyTokens": ("TypographyRole", "TypographyToken"),
    "MotionSchemeKeyTokens": ("MotionRole", "MotionSchemeToken"),
}
FOUNDATION = {
    "PaletteTokens", "ColorDarkTokens", "ColorLightTokens", "ElevationTokens", "ShapeTokens",
    "MeasurementTokens", "StateLayerTokens", "TypefaceTokens", "TypeScaleTokens", "TypographyTokens",
    "MotionTokens", "StandardMotionTokens", "ExpressiveMotionTokens", *ROLES,
}
BUTTON = {
    "BaselineButtonTokens", "FilledButtonTokens", "ElevatedButtonTokens", "FilledTonalButtonTokens",
    "OutlinedButtonTokens", "TextButtonTokens", "ButtonXSmallTokens", "ButtonSmallTokens",
    "ButtonMediumTokens", "ButtonLargeTokens", "ButtonXLargeTokens",
}
VALUE = re.compile(r"    (?:inline |const )?val (\w+)(?:\s*:\s*[\w.]+)?(?:\s+get\(\))?\s*= *([^\n]+)")
NUMBER = r"-?\d+(?:\.\d+)?"
LICENSE = """// Derived from AndroidX Compose Material 3 token sources.
// Copyright The Android Open Source Project
// SPDX-License-Identifier: Apache-2.0
"""


def load_tokens(repo, revision):
    archive = subprocess.run(
        ["git", "-C", str(repo), "archive", revision, TOKEN_DIR],
        check=True, capture_output=True,
    )
    with tarfile.open(fileobj=io.BytesIO(archive.stdout)) as files:
        return {
            Path(item.name).stem: files.extractfile(item).read().decode()
            for item in files if item.isfile() and item.name.endswith(".kt")
        }


def parse_tokens(name, source):
    _, found, body = source.partition(f"internal object {name} {{")
    if not found:
        raise ValueError(f"{name}.kt: expected a token object")
    body = re.sub(r"//[^\n]*", "", body).strip("\n")
    body, footer = body.rsplit("}", 1)
    if footer.strip():
        raise ValueError(f"{name}.kt: unexpected content after token object")
    declarations = []
    end = 0
    for match in VALUE.finditer(body):
        if body[end:match.start()].strip():
            raise ValueError(f"{name}.kt: unexpected declaration {body[end:match.start()].strip()!r}")
        declarations.append((match[1], match[2].strip()))
        end = match.end()
    if body[end:].strip() or not declarations:
        raise ValueError(f"{name}.kt: unparsed token declarations")
    if len({name for name, _ in declarations}) != len(declarations):
        raise ValueError(f"{name}.kt: duplicate token name")
    return declarations


def parse_typography(source):
    declarations = []
    for match in re.finditer(
        r"    val (\w+): TextStyle\s+inline get\(\) =\s+DefaultTextStyle\.copy\(([^)]+)\)",
        source,
    ):
        name = match[1]
        fields = {
            key: value for key, value in re.findall(r"(\w+) = (.*),", match[2])
        }
        family = fields.pop("fontFamily").removeprefix("fontFamily ?: ")
        size = fields.pop("fontSize")
        line_height = fields.pop("lineHeight")
        tracking = fields.pop("letterSpacing")
        weight = fields.pop("fontWeight")
        if fields:
            raise ValueError(f"TypographyTokens.kt: unsupported properties for {name}")
        declarations.append((name, f"TypographyValue({size}, {line_height}, {tracking}, {weight}, {family})"))
    if len(declarations) != len(re.findall(r"^    val ", source, re.M)):
        raise ValueError("TypographyTokens.kt: unparsed text styles")
    return declarations


def render_value(group, key, value, groups):
    if group in ROLES:
        return f"{ROLES[group][0]}::{key}"
    if m := re.fullmatch(rf"({NUMBER})(f|\.(?:dp|sp))?", value):
        kind = "float" if m[2] == "f" else "Scalar"
        number = m[1]
        return f"{kind}({number})"
    if m := re.fullmatch(r"(\w+)\.(\w+)", value):
        owner, name = m.groups()
        if (owner, name) == ("FontFamily", "SansSerif"):
            return '"sans"_str'
        weights = {"Normal": 400, "Medium": 500, "Bold": 700}
        if owner == "FontWeight" and name in weights:
            return f"{weights[name]}u"
        if owner in groups and name in groups[owner]:
            return f"{owner}::{name}"
    if value in groups[group]:
        return value
    if re.fullmatch(r'"[^"\\]*"', value):
        return f"{value}_str"
    if value == "CircleShape":
        return "ShapeSpec{}"
    if value == "RectangleShape":
        return "ShapeSpec{ShapeKind::Rectangle, {}, false}"
    if m := re.fullmatch(r"Color\((0x[0-9a-fA-F]{8})\)", value):
        return f"{m[1]}u"
    if m := re.fullmatch(r"FontWeight\((\d+)\)", value):
        return f"{m[1]}u"
    if m := re.fullmatch(rf"CornerSize\(({NUMBER})\.dp\)", value):
        return f"Scalar({m[1]})"
    if m := re.fullmatch(r"RoundedCornerShape\(([^)]+)\)", value):
        corners = ", ".join(render_value(group, key, v.strip(), groups) for v in m[1].split(","))
        if len(m[1].split(",")) == 1:
            return f"ShapeSpec::rounded({corners})"
        if len(m[1].split(",")) == 4:
            return f"ShapeSpec::rounded({{{corners}}}, true)"
    if m := re.fullmatch(r"(CubicBezierEasing|TypographyValue)\(([^)]+)\)", value):
        kind = "CubicBezier" if m[1] == "CubicBezierEasing" else m[1]
        fields = ", ".join(render_value(group, key, v.strip(), groups) for v in m[2].split(","))
        return f"{kind}{{{fields}}}"
    raise ValueError(f"{group}.kt: {key} has unsupported value {value!r}")


def order_groups(groups, values, available):
    remaining = set(groups)
    while remaining:
        for group in sorted(remaining):
            dependencies = {
                owner for value in values[group].values()
                for owner in re.findall(r"(\w+)::\w+", value)
                if owner in values and owner != group
            }
            if dependencies <= available:
                yield group
                available.add(group)
                remaining.remove(group)
                break
        else:
            raise ValueError(f"unresolved token module dependencies: {sorted(remaining)}")


def header(module, revision):
    return (
        f"{LICENSE}// Generated by tools/generate_tokens.py from AndroidX {revision}.\n"
        "// clang-format off\n\n"
        f"export module {module};\n"
    )


def generate_roles(groups, revision):
    result = header("vui.material3.tokens.roles", revision)
    result += "\nexport namespace vui::material3 {\n"
    for group, (role, constructor) in ROLES.items():
        entries = groups[group]
        ids = [f"{constructor}({i})" for i in range(len(entries))]
        if list(entries.values()) != ids:
            raise ValueError(f"{group}.kt: expected sequential role IDs")
        result += f"enum class {role} {{\n"
        result += "".join(f"    {name},\n" for name in entries)
        result += "    Count,\n};\n"
    return result + "} // namespace vui::material3\n"


def generate_group(module, names, values, sources, revision):
    result = header(f"vui.material3.tokens.{module}", revision)
    imports = ["vui.material3.tokens", "vui.material3.tokens.foundation"] if module != "foundation" else ["vui.material3.tokens"]
    result += "".join(f"import {dependency};\n" for dependency in imports)
    result += "\nusing namespace rstd::literals;\n\nexport namespace vui::material3::tokens {\n"
    if module == "foundation":
        result += "\nstruct TypographyValue {\n"
        result += "    Scalar size, line_height, tracking;\n    unsigned weight;\n"
        result += "    rstd::ref<rstd::str> family;\n};\n\n"
    for group in order_groups(names, values, set(FOUNDATION) if module != "foundation" else set()):
        version = re.search(r"^// VERSION: (.+)$", sources[group], re.M)
        result += f"// {group}.kt" + (f" ({version[1]})" if version else "") + "\n"
        result += f"namespace {group} {{\n"
        result += "".join(f"inline constexpr auto {key} = {value};\n" for key, value in values[group].items())
        if group == "TypographyTokens":
            result += "inline constexpr TypographyValue ByRole[]{\n"
            result += "".join(f"    {key},\n" for key in values["TypographyKeyTokens"])
            result += "};\n"
        if group in {"ColorLightTokens", "ColorDarkTokens"}:
            if set(values[group]) != set(values["ColorSchemeKeyTokens"]):
                raise ValueError(f"{group}.kt: color values and role keys differ")
            result += "inline constexpr Index ByRole[]{\n"
            result += "".join(f"    {key},\n" for key in values["ColorSchemeKeyTokens"])
            result += "};\n"
        result += "}\n\n"
    return result + "} // namespace vui::material3::tokens\n"


def main():
    parser = argparse.ArgumentParser(description="Translate the pinned AndroidX Material 3 token declarations.")
    parser.add_argument("androidx", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    sources = load_tokens(args.androidx, REVISION)
    groups = {
        name: dict(parse_typography(source) if name == "TypographyTokens" else parse_tokens(name, source))
        for name, source in sources.items()
    }
    if set(groups["TypographyTokens"]) != set(groups["TypographyKeyTokens"]):
        raise ValueError("TypographyTokens.kt: text styles and role keys differ")
    values = {
        group: {key: render_value(group, key, value, groups) for key, value in entries.items()}
        for group, entries in groups.items()
    }
    outputs = {"roles": generate_roles(groups, REVISION)}
    for module, names in (
        ("foundation", FOUNDATION),
        ("button", BUTTON),
        ("slider", {"SliderTokens"}),
        ("components", set(sources) - FOUNDATION - BUTTON - {"SliderTokens"}),
    ):
        outputs[module] = generate_group(module, names, values, sources, REVISION)
    for name, content in outputs.items():
        path = OUTPUT / f"{name}.cppm"
        if args.check:
            if not path.is_file() or path.read_text() != content:
                raise ValueError(f"outdated output: {path}")
        else:
            path.write_text(content)
    print(f"{len(sources)} AndroidX token files, {sum(map(len, values.values()))} declarations")


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        print(error.stderr.decode().strip(), file=sys.stderr)
        sys.exit(1)
    except (IndexError, KeyError, OSError, ValueError) as error:
        print(f"generate_tokens: {error}", file=sys.stderr)
        sys.exit(1)
