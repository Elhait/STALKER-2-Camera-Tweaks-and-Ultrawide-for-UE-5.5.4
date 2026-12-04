"""Generate the standalone SVGs for the development story."""

import argparse
from copy import deepcopy
from dataclasses import dataclass
from functools import lru_cache
import json
from math import ceil
import os
from pathlib import Path
import re
from string import Template
import subprocess
from xml.etree import ElementTree as ET
from xml.sax.saxutils import escape


ASSETS = Path(__file__).resolve().parents[1] / "assets"
ILLUSTRATIONS = ASSETS / "images/development-story"
SOURCES = ASSETS / "illustration-sources"
SVG_URI = "http://www.w3.org/2000/svg"
XLINK_URI = "http://www.w3.org/1999/xlink"
SVG = f"{{{SVG_URI}}}"
ET.register_namespace("", SVG_URI)
ET.register_namespace("xlink", XLINK_URI)
FONT_DIR = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts"
FONT_FILES = {"Segoe UI": "segoeui.ttf", "Arial": "arial.ttf"}

THEME = {
    "font": "Segoe UI, Arial, sans-serif",
    "background": "#212830", "panel": "#26323B", "inset": "#192026",
    "border": "#3B505E", "heading": "#D5DDE3", "body": "#B5C7D3", "muted": "#8496A3",
    "info": "#79C7FF", "success": "#8BE5B0", "warning": "#FFD080",
    "error": "#F08080", "alternative": "#B9A3E8",
    "line": 2, "emphasis-line": 3, "plot-line": 4, "range-line": 7,
    "card-radius": 16, "chip-radius": 10, "detail-radius": 6,
    "dash": "8 6", "short-dash": "5 4", "long-dash": "10 5",
}
TYPE = {
    "axis": 16, "detail": 17, "caption": 18, "compact": 19, "copy": 20,
    "label": 21, "subheading": 22, "subtitle": 23, "section": 24,
    "emphasis": 26, "figure": 30, "category": 18, "title": 42,
}
LEFT, RIGHT = 48, 1152
CANVAS_WIDTH = 1200
MARGIN = 20
LINE_HEIGHT = 28
FONT_ALLOWANCE = 12


def ink_bounds(svg, family):
    font = (FONT_DIR / FONT_FILES[family]).as_posix()
    result = subprocess.check_output(
        [
            "magick", "-limit", "thread", "1", "-background", "none",
            "-font", font, "svg:-", "-alpha", "extract", "-threshold", "0",
            "-format", "%wx%h %@",
            "info:",
        ],
        input=svg.encode("utf-8"),
        timeout=12,
    )
    bounds = re.fullmatch(rb"(\d+)x(\d+) (\d+)x(\d+)\+(\d+)\+(\d+)", result)
    if not bounds:
        raise ValueError(f"Could not measure SVG: {result!r}")
    return tuple(map(int, bounds.groups()))


@lru_cache(maxsize=1024)
def text_width(text, size, weight=400):
    # Measure the same SVG glyphs used in the finished file in both local fonts.
    canvas_width = ceil(2 * size * (len(text) + 2))
    canvas_height = ceil(4 * size)
    widths = []
    for family in FONT_FILES:
        svg = (
            '<svg xmlns="http://www.w3.org/2000/svg" '
            f'width="{canvas_width}" height="{canvas_height}">'
            f'<text x="{size:g}" y="{size * 2:g}" font-family="{family}" '
            f'font-size="{size:g}" font-weight="{weight}">{escape(text)}</text></svg>'
        )
        _, _, width, _, x, _ = ink_bounds(svg, family)
        widths.append(x + width - size)
    return max(widths)


def wrap(paragraph, size, width, weight):
    words = paragraph.split(" ")
    lines = []
    while words:
        if text_width(" ".join(words), size, weight) <= width:
            lines.append(" ".join(words))
            break
        low, high = 1, len(words) - 1
        best = 0
        while low <= high:
            count = (low + high) // 2
            if text_width(" ".join(words[:count]), size, weight) <= width:
                best = count
                low = count + 1
            else:
                high = count - 1
        if not best:
            raise ValueError(f"Word exceeds the footer width: {words[0]}")
        lines.append(" ".join(words[:best]))
        words = words[best:]
    return lines



def fragment(element):
    xml = ET.tostring(element, encoding="unicode")
    return xml.replace(f' xmlns="{SVG_URI}"', "", 1).replace(
        f' xmlns:xlink="{XLINK_URI}"', "", 1
    )


@dataclass(frozen=True)
class TextBlock:
    lines: list[str]
    size: float
    line_height: int

    @property
    def height(self):
        return self.size + (len(self.lines) - 1) * self.line_height

    def fill(self, node, text, y):
        x = node.get("x")
        node.set("y", f"{y:g}")
        node.set("font-size", f"{self.size:g}")
        if len(self.lines) == 1:
            node.text = self.lines[0]
            return
        node.set("aria-label", text)
        for i, line in enumerate(self.lines):
            span = ET.SubElement(node, SVG + "tspan", {"x": x, "y": f"{y + i * self.line_height:g}"})
            span.text = line
            if i + 1 != len(self.lines):
                span.tail = " "


def prepare_text(text, size, width, weight, step=LINE_HEIGHT):
    text = " ".join(text.split())
    if not text:
        raise ValueError("Empty illustration text")
    return TextBlock(wrap(text, size, width, weight), size, step)


def paragraph(text, label_id, y, style, color, weight, step=LINE_HEIGHT):
    node = ET.Element(SVG + "text", {
        "id": label_id, "x": str(LEFT), "fill": THEME[color], "font-weight": str(weight),
        "text-anchor": "start",
    })
    block = prepare_text(text, TYPE[style], RIGHT - LEFT - FONT_ALLOWANCE, weight, step)
    block.fill(node, text, y)
    return fragment(node), block.height - block.size


def header(strings):
    output = []
    growth = 0
    for i, (key, y, color, weight, step) in enumerate([
        ("category", 52, "info", 700, 26),
        ("title", 102, "heading", 700, 51),
        ("subtitle", 142, "body", 400, 29),
    ], 1):
        xml, extra = paragraph(strings[key], f"label-{i:03}", y + growth, key, color, weight, step)
        output.append(xml)
        growth += extra
    return "\n".join(output), growth


def footer(strings, label_id, y):
    if label_id is None:
        return "", 0
    text, growth = paragraph(strings["footer"], label_id, y + 27, "copy", "body", 400)
    divider = (
        f'<polyline points="{LEFT},{y:g} {RIGHT},{y:g}" fill="none" '
        f'stroke="{THEME["border"]}" stroke-width="{THEME["line"]}" '
        'stroke-linecap="round" stroke-linejoin="round"/>'
    )
    return divider + "\n" + text, growth


def style_node(source):
    node = deepcopy(source)
    for key, value in source.attrib.items():
        if key.startswith("data-"):
            del node.attrib[key]
        elif value.startswith("@"):
            node.set(key, str(THEME[value[1:]]))
    return node


def fitted_label(text, size, width, weight):
    # Charts and arrow labels have authored anchors and a finite horizontal slot.
    measured = text_width(text, size, weight)
    fitted = size if measured <= width else int(size * width / measured)
    if fitted < 14 or (fitted != size and text_width(text, fitted, weight) > width):
        raise ValueError(f"Text exceeds the diagram slot ({width:g} px): {text}")
    return TextBlock([text], fitted, LINE_HEIGHT)


def constrained_paragraph(text, size, width, weight, rows, step):
    for candidate in range(size, 13, -1):
        block = prepare_text(text, candidate, width, weight, step)
        if len(block.lines) <= rows:
            return block
    raise ValueError(f"Paragraph exceeds the diagram slot ({width:g} px, {rows} rows): {text}")


def body_layout(elements, strings, language):
    bodies = {}
    card_growth = {}
    bands = {}
    for src in elements:
        card = src.get("data-card")
        if card and src.tag == SVG + "rect":
            card_growth[card] = 0
        if src.tag != SVG + "text":
            continue
        label_id = src.get("id")
        text = strings[label_id]
        size = TYPE[src.get("data-style")]
        weight = int(src.get("font-weight", "400"))
        width = float(src.get("data-width"))
        y = float(src.get("y"))
        node = style_node(src)
        if card:
            block = prepare_text(text, size, width - FONT_ALLOWANCE, weight)
            reserved = size + (int(src.get("data-lines", "1")) - 1) * LINE_HEIGHT
            block.fill(node, text, y + card_growth[card])
            card_growth[card] += block.height - reserved
        elif src.get("data-lines"):
            block = constrained_paragraph(
                text, size, width, weight, int(src.get("data-lines")), float(src.get("data-step"))
            )
            block.fill(node, text, y)
        else:
            # The existing Ukrainian labels already fit these authored diagrams.
            # Translated labels are measured against the same visual slots.
            block = TextBlock([text], size, LINE_HEIGHT) if language == "uk" else fitted_label(
                text, size, width, weight
            )
            block.fill(node, text, y)
        bodies[label_id] = node
    for src in elements:
        card = src.get("data-card")
        if src.tag == SVG + "rect" and card:
            bottom = float(src.get("y")) + float(src.get("height"))
            bands[bottom] = max(bands.get(bottom, 0), card_growth[card])

    def top(node):
        if "y" in node.attrib:
            return float(node.get("y"))
        if "cy" in node.attrib:
            return float(node.get("cy"))
        if "points" in node.attrib:
            return min(float(p.split(",")[1]) for p in node.get("points").split())
        # Unique paths in diagrams keep their geometry.
        return 0

    xml = []
    for src in elements:
        node = bodies[src.get("id")] if src.tag == SVG + "text" else style_node(src)
        card = src.get("data-card")
        if card and src.tag == SVG + "rect":
            bottom = float(src.get("y")) + float(src.get("height"))
            node.set("height", f'{float(src.get("height")) + bands[bottom]:g}')
        y = top(src)
        offset = sum(growth for bottom, growth in bands.items() if y >= bottom)
        content = fragment(node)
        if offset:
            content = f'<g transform="translate(0 {offset:g})">{content}</g>'
        xml.append(content)
    return "\n".join(xml), sum(bands.values())


def generate(source_path, strings, language, template):
    src = ET.parse(source_path).getroot()
    definitions = src.find(SVG + "defs")
    if src.get("data-scene"):
        defs_file = SOURCES / (src.get("data-scene") + ".svg")
        defs = defs_file.read_text(encoding="utf-8").strip()
    else:
        defs = fragment(definitions) if definitions is not None else ""
    head, head_growth = header(strings)
    body, body_growth = body_layout(list(src.find(SVG + "g")), strings, language)
    if head_growth:
        body = f'<g transform="translate(0 {head_growth:g})">\n{body}\n</g>'
    foot, foot_growth = footer(
        strings, src.get("data-footer-id"), float(src.get("data-footer-y", "0")) + head_growth + body_growth
    )
    art_height = int(src.get("data-art-height")) + head_growth + body_growth + foot_growth
    values = dict(
        language=language, title=escape(strings.get("accessible-title", strings["title"])), description=escape(strings["description"]),
        definitions=defs, font=THEME["font"], canvas_width=CANVAS_WIDTH, canvas_height=art_height,
        header=head, body=body, footer=foot,
    )
    mask = template.substitute(
        values, width=CANVAS_WIDTH, height=art_height, viewBox=f"0 0 {CANVAS_WIDTH} {art_height}",
        background="none",
    )
    _, _, width, height, x, y = ink_bounds(mask, "Segoe UI")
    if not (x >= MARGIN and y >= MARGIN and x + width + MARGIN <= CANVAS_WIDTH and y + height + MARGIN <= art_height):
        raise ValueError(f"Layout exceeds the canvas: {source_path.name}")
    width += 2 * MARGIN
    height += 2 * MARGIN
    xml = template.substitute(
        values, width=width, height=height, viewBox=f"{x - MARGIN} {y - MARGIN} {width} {height}",
        background=THEME["background"],
    )
    ET.fromstring(xml)
    return ("\n".join(line.rstrip() for line in xml.splitlines()).rstrip() + "\n").encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="*", type=Path, help="Illustration paths; defaults to the whole set")
    parser.add_argument("--lang", choices=("uk", "en"), default="uk", help="Language catalog to compile")
    parser.add_argument("--check", action="store_true", help="Report stale outputs without writing")
    args = parser.parse_args()
    template = Template((SOURCES / "template.svg").read_text(encoding="utf-8"))
    locale = json.loads((SOURCES / f"{args.lang}.json").read_text(encoding="utf-8"))
    master = json.loads((SOURCES / "uk.json").read_text(encoding="utf-8"))
    names = [p.name.removesuffix(".en.svg") + ".svg" if p.name.endswith(".en.svg") else p.name for p in args.files] or [name + ".svg" for name in sorted(master)]
    missing = [name for name in names if Path(name).stem not in master or
               set(locale.get(Path(name).stem, ())) != set(master[Path(name).stem])]
    if missing:
        parser.error(f"Incomplete {args.lang} catalog: " + ", ".join(missing))
    changed = False
    for name in names:
        stem = Path(name).stem
        basename = name if args.lang == "uk" else stem + ".en.svg"
        path = ILLUSTRATIONS / basename
        output = generate(SOURCES / name, locale[stem], args.lang, template)
        if not path.exists() or path.read_bytes().replace(b"\r\n", b"\n") != output:
            print(basename, flush=True)
            changed = True
            if not args.check:
                path.write_bytes(output)
    return int(args.check and changed)


if __name__ == "__main__":
    raise SystemExit(main())
