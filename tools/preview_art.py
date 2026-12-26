#!/usr/bin/env python3
"""Validate Peblolo pixel-art grid sources and render review mockups.

Checks:
- Exact canvas dimensions (18x18 tiles/actors, 12x12 HUD icons).
- Strict Pebble Time 2 (emery) 64-color RGB222 palette (channels in 00/55/AA/FF).
- At most 15 opaque colors per frame (ready for 4bpp packed C export).

Outputs (saved to art/previews/ and copied to the artifact dir if configured):
- sprite_sheet.png     4x labeled contact sheet + 3x3 tiling checks
- room_mockups.png     3x Rooms 1, 5, 8, 11 (200x228 Pebble Time 2) + 1x native strip
- title_and_menus.png  3x Harbor/Title screen + Pause screen (200x228)
"""

from __future__ import annotations

import json
import os
import re
import shutil
import sys
from pathlib import Path
from typing import Dict, List, Optional, Tuple

from PIL import Image, ImageDraw, ImageFont

REPO_ROOT = Path(__file__).resolve().parent.parent
ART_DIR = REPO_ROOT / "art"
OUT_DIR = ART_DIR / "previews"
ROOMS_C = REPO_ROOT / "src" / "c" / "rooms.c"
ARTIFACT_DIR = Path(
    "/Users/jensen/.gemini/antigravity/brain/d5e1c87b-b2c5-45bb-9480-5ec9de75f94e"
)

VALID_CHANNELS = {0x00, 0x55, 0xAA, 0xFF}
HEX_RE = re.compile(r"^#([0-9A-Fa-f]{2})([0-9A-Fa-f]{2})([0-9A-Fa-f]{2})$")

SCREEN_W = 200
SCREEN_H = 228
FIELD_X = 1
FIELD_Y = 1
TILE = 18
HUD_Y = 200


def parse_pebble_color(hex_str: str, label: str) -> Tuple[int, int, int, int]:
    m = HEX_RE.match(hex_str)
    if not m:
        raise ValueError(f"{label}: invalid hex color {hex_str!r}")
    r, g, b = (int(m.group(i), 16) for i in (1, 2, 3))
    for ch_name, ch_val in (("R", r), ("G", g), ("B", b)):
        if ch_val not in VALID_CHANNELS:
            raise ValueError(
                f"{label}: color {hex_str} channel {ch_name}=0x{ch_val:02X} is not exact "
                "Pebble 64-color RGB222 (must be 00, 55, AA, or FF)"
            )
    return (r, g, b, 255)


def load_set(path: Path, expected_size: Tuple[int, int]) -> Dict[str, Image.Image]:
    data = json.loads(path.read_text(encoding="utf-8"))
    cw, ch = data["canvas"]
    if (cw, ch) != expected_size:
        raise ValueError(f"{path.name}: expected canvas {expected_size}, got {(cw, ch)}")

    palette: Dict[str, Optional[Tuple[int, int, int, int]]] = {}
    for key, val in data["palette"].items():
        if len(key) != 1:
            raise ValueError(f"{path.name}: palette key {key!r} must be 1 char")
        if val is None:
            palette[key] = None
        else:
            palette[key] = parse_pebble_color(val, f"{path.name}[{key}]")

    frames: Dict[str, Image.Image] = {}
    errors: List[str] = []
    for frame in data["frames"]:
        name = frame["name"]
        rows = frame["rows"]
        if len(rows) != ch:
            errors.append(f"{path.name}#{name}: expected {ch} rows, got {len(rows)}")
            continue
        img = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
        px = img.load()
        used_opaque = set()
        for y, row in enumerate(rows):
            if len(row) != cw:
                errors.append(
                    f"{path.name}#{name} row {y}: expected width {cw}, got {len(row)} ({row!r})"
                )
                continue
            for x, ch_key in enumerate(row):
                if ch_key not in palette:
                    errors.append(f"{path.name}#{name} ({x},{y}): unknown key {ch_key!r}")
                    continue
                rgba = palette[ch_key]
                if rgba is not None:
                    px[x, y] = rgba
                    used_opaque.add(rgba)
        if len(used_opaque) > 15:
            errors.append(
                f"{path.name}#{name}: uses {len(used_opaque)} opaque colors (max 15 for 4bpp)"
            )
        frames[name] = img
        print(f"  OK {path.name}#{name}: {cw}x{ch}, {len(used_opaque)} opaque colors")

    if errors:
        raise ValueError("\n".join(errors))
    return frames


def parse_rooms_c(path: Path) -> List[Dict[str, object]]:
    text = path.read_text(encoding="utf-8")
    pattern = re.compile(
        r'\.name\s*=\s*"([^"]+)".*?\.rows\s*=\s*\{(.*?)\}(?:\s*,\s*\.grant\s*=\s*\{([^}]*)\})?',
        re.S,
    )
    rooms: List[Dict[str, object]] = []
    for m in pattern.finditer(text):
        name = m.group(1)
        rows_block = m.group(2)
        rows = re.findall(r'"([^"]{11})"', rows_block)
        if len(rows) != 11:
            raise ValueError(f"Room {name}: expected 11 rows, found {len(rows)}")
        grant_raw = m.group(3) or ""
        grants = re.findall(r"\[([A-Z]+)\]\s*=\s*(\d+)", grant_raw)
        rooms.append({"name": name, "rows": rows, "grants": grants})
    if len(rooms) < 12:
        raise ValueError(f"Expected 12 rooms in rooms.c, found {len(rooms)}")
    return rooms


# Crisp 5x7 bitmap pixel font for authentic NES HUD & title captions
FONT_3X5 = {
    "0": ["111", "101", "101", "101", "111"],
    "1": ["010", "110", "010", "010", "111"],
    "2": ["111", "001", "111", "100", "111"],
    "3": ["111", "001", "111", "001", "111"],
    "4": ["101", "101", "111", "001", "001"],
    "5": ["111", "100", "111", "001", "111"],
    "6": ["111", "100", "111", "101", "111"],
    "7": ["111", "001", "010", "010", "010"],
    "8": ["111", "101", "111", "101", "111"],
    "9": ["111", "101", "111", "001", "111"],
    "A": ["010", "101", "111", "101", "101"],
    "B": ["110", "101", "110", "101", "110"],
    "C": ["111", "100", "100", "100", "111"],
    "D": ["110", "101", "101", "101", "110"],
    "E": ["111", "100", "110", "100", "111"],
    "F": ["111", "100", "110", "100", "100"],
    "G": ["111", "100", "101", "101", "111"],
    "H": ["101", "101", "111", "101", "101"],
    "I": ["111", "010", "010", "010", "111"],
    "J": ["001", "001", "001", "101", "111"],
    "K": ["101", "101", "110", "101", "101"],
    "L": ["100", "100", "100", "100", "111"],
    "M": ["101", "111", "111", "101", "101"],
    "N": ["111", "101", "101", "101", "101"],
    "O": ["111", "101", "101", "101", "111"],
    "P": ["111", "101", "111", "100", "100"],
    "Q": ["111", "101", "101", "111", "001"],
    "R": ["111", "101", "110", "101", "101"],
    "S": ["111", "100", "111", "001", "111"],
    "T": ["111", "010", "010", "010", "010"],
    "U": ["101", "101", "101", "101", "111"],
    "V": ["101", "101", "101", "101", "010"],
    "W": ["101", "101", "111", "111", "101"],
    "X": ["101", "101", "010", "101", "101"],
    "Y": ["101", "101", "010", "010", "010"],
    "Z": ["111", "001", "010", "100", "111"],
    "/": ["001", "001", "010", "100", "100"],
    ":": ["000", "010", "000", "010", "000"],
    "-": ["000", "000", "111", "000", "000"],
    "<": ["001", "010", "100", "010", "001"],
    ">": ["100", "010", "001", "010", "100"],
    "!": ["010", "010", "010", "000", "010"],
    ".": ["000", "000", "000", "000", "010"],
    "&": ["010", "101", "010", "101", "011"],
    "(": ["010", "100", "100", "100", "010"],
    ")": ["010", "001", "001", "001", "010"],
    " ": ["000", "000", "000", "000", "000"],
}


def draw_pixel_text(
    img: Image.Image,
    text: str,
    x: int,
    y: int,
    color: Tuple[int, int, int, int],
    scale: int = 1,
    shadow: Optional[Tuple[int, int, int, int]] = None,
    align: str = "left",
    box_w: int = 0,
) -> None:
    s = text.upper()
    adv = 4 * scale
    tw = len(s) * adv - scale if s else 0
    ox = x
    if align == "center" and box_w:
        ox = x + (box_w - tw) // 2
    elif align == "right" and box_w:
        ox = x + box_w - tw
    px = img.load()
    w, h = img.size
    for idx, ch in enumerate(s):
        glyph = FONT_3X5.get(ch, FONT_3X5[" "])
        gx = ox + idx * adv
        for gy_i, row in enumerate(glyph):
            for gx_i, bit in enumerate(row):
                if bit != "1":
                    continue
                if shadow is not None:
                    for sy in range(scale):
                        for sx in range(scale):
                            tx, ty = gx + gx_i * scale + sx + scale, y + gy_i * scale + sy + scale
                            if 0 <= tx < w and 0 <= ty < h:
                                px[tx, ty] = shadow
        for gy_i, row in enumerate(glyph):
            for gx_i, bit in enumerate(row):
                if bit != "1":
                    continue
                for sy in range(scale):
                    for sx in range(scale):
                        tx, ty = gx + gx_i * scale + sx, y + gy_i * scale + sy
                        if 0 <= tx < w and 0 <= ty < h:
                            px[tx, ty] = color


def draw_wall_shadow(img: Image.Image, x: int, y: int, left: bool, top: bool) -> None:
    """Apply Lolo's signature crisp checkerboard shadow east/south of walls."""
    px = img.load()
    shadow = (0, 0, 0, 255)
    if left:
        for dy in range(TILE):
            for dx in range(4):
                if (dx + dy) % 2 == 0:
                    px[x + dx, y + dy] = shadow
    if top:
        for dy in range(3):
            for dx in range(TILE):
                if (dx + dy) % 2 == 0:
                    px[x + dx, y + dy] = shadow


def render_room(
    tiles: Dict[str, Image.Image],
    actors: Dict[str, Image.Image],
    hud: Dict[str, Image.Image],
    room_rows: List[str],
    room_num: int,
    lives: int = 5,
    hearts_got: int = 0,
    hearts_total: int = 3,
    shots: int = 0,
    tool: Optional[str] = None,
    beacon_ready: bool = False,
    exit_open: bool = False,
    hunter_awake: bool = False,
    extra_overlays: Optional[List[Tuple[int, int, str, str]]] = None,
) -> Image.Image:
    scr = Image.new("RGBA", (SCREEN_W, SCREEN_H), (0, 0, 0, 255))
    side = 11

    def is_wall(r: int, c: int) -> bool:
        return 0 <= r < side and 0 <= c < side and room_rows[r][c] == "#"

    # Ground + tiles
    for r in range(side):
        for c in range(side):
            ch = room_rows[r][c]
            x = FIELD_X + c * TILE
            y = FIELD_Y + r * TILE
            is_border = r in (0, side - 1) or c in (0, side - 1)

            if ch == "#":
                if is_border:
                    if c in (0, side - 1) and r not in (0, side - 1):
                        scr.alpha_composite(tiles["wall_outer_side"], (x, y))
                    else:
                        scr.alpha_composite(tiles["wall_outer"], (x, y))
                else:
                    scr.alpha_composite(tiles["wall_inner"], (x, y))
                continue

            if ch == "E":
                scr.alpha_composite(tiles["wall_top_ledge"] if r == 0 else tiles["floor"], (x, y))
                scr.alpha_composite(tiles["exit_open" if exit_open else "exit_closed"], (x, y))
                continue

            # Base terrain under object
            if ch == "~":
                water_key = "water_0" if (r + c) % 2 == 0 else "water_1"
                scr.alpha_composite(tiles[water_key], (x, y))
            elif ch == "u":
                scr.alpha_composite(tiles["current_n"], (x, y))
            elif ch == "r":
                scr.alpha_composite(tiles["current_e"], (x, y))
            elif ch == "d":
                scr.alpha_composite(tiles["current_s"], (x, y))
            elif ch == "l":
                scr.alpha_composite(tiles["current_w"], (x, y))
            elif ch == "!":
                lava_key = "lava_0" if (r + c) % 2 == 0 else "lava_1"
                scr.alpha_composite(tiles[lava_key], (x, y))
            elif ch == ":":
                scr.alpha_composite(tiles["sand"], (x, y))
            elif ch == "+":
                scr.alpha_composite(tiles["grass"], (x, y))
            elif ch == "c":
                scr.alpha_composite(tiles["bridge_crack1"], (x, y))
            elif ch == "k":
                scr.alpha_composite(tiles["bridge_crack2"], (x, y))
            elif ch == "=":
                scr.alpha_composite(tiles["bridge_v"], (x, y))
            else:
                scr.alpha_composite(tiles["floor"], (x, y))

            # Signature Lolo wall-cast shadows onto walkable/open tiles
            if ch not in ("~", "u", "r", "d", "l", "!") and (is_wall(r, c - 1) or is_wall(r - 1, c)):
                draw_wall_shadow(scr, x, y, left=is_wall(r, c - 1), top=is_wall(r - 1, c))

            # Tile-level props/items
            if ch == "R":
                scr.alpha_composite(tiles["boulder"], (x, y))
            elif ch == "T":
                scr.alpha_composite(tiles["bush"], (x, y))
            elif ch == "o":
                scr.alpha_composite(tiles["heart"], (x, y))
            elif ch == "*":
                scr.alpha_composite(tiles["heart_charged"], (x, y))
            elif ch == "V":
                scr.alpha_composite(
                    tiles["chest_open" if (beacon_ready or exit_open) else "chest_closed"], (x, y)
                )
            elif ch == "P":
                scr.alpha_composite(tiles["relay_on" if beacon_ready else "relay_off"], (x, y))
            elif ch == "^":
                scr.alpha_composite(tiles["gate_n"], (x, y))
            elif ch == ">":
                scr.alpha_composite(tiles["gate_e"], (x, y))
            elif ch == "v":
                scr.alpha_composite(tiles["gate_s"], (x, y))
            elif ch == "<":
                scr.alpha_composite(tiles["gate_w"], (x, y))

    # Blocks & actors from map chars
    for r in range(side):
        for c in range(side):
            ch = room_rows[r][c]
            x = FIELD_X + c * TILE
            y = FIELD_Y + r * TILE
            if ch == "B":
                scr.alpha_composite(tiles["block"], (x, y))
            elif ch == "@":
                scr.alpha_composite(actors["hero_e"], (x, y))
            elif ch == "S":
                scr.alpha_composite(actors["sentry_w"], (x, y))
            elif ch == "C":
                scr.alpha_composite(actors["crawler_0"], (x, y))
            elif ch == "H":
                scr.alpha_composite(actors["hpatrol_0"], (x, y))
            elif ch == "D":
                scr.alpha_composite(actors["vpatrol_0"], (x, y))
            elif ch == "M":
                scr.alpha_composite(
                    actors["hunter_awake" if hunter_awake else "hunter_sleep"], (x, y)
                )
            elif ch == "K":
                scr.alpha_composite(actors["snakey_l"], (x, y))
            elif ch == "G":
                scr.alpha_composite(actors["medusa_1"], (x, y))
            elif ch in ("W", "Z"):
                scr.alpha_composite(actors["donmedusa_0"], (x, y))
            elif ch == "L":
                scr.alpha_composite(actors["leeper_0"], (x, y))
            elif ch == "Y":
                scr.alpha_composite(actors["rocky_0"], (x, y))

    # Extra state overlays (e.g. egg raft floating on water, magic bolt, block seated on relay)
    if extra_overlays:
        for r, c, bank, sprite_name in extra_overlays:
            x = FIELD_X + c * TILE
            y = FIELD_Y + r * TILE
            src = tiles if bank == "tiles" else actors
            scr.alpha_composite(src[sprite_name], (x, y))

    # Lolo-inspired compact NES bottom HUD (y = 200..227)
    d = ImageDraw.Draw(scr)
    d.rectangle([0, HUD_Y, SCREEN_W - 1, SCREEN_H - 1], fill=(0, 0, 0, 255))
    d.line([0, HUD_Y, SCREEN_W - 1, HUD_Y], fill=(255, 170, 85, 255))

    white = (255, 255, 255, 255)
    pink = (255, 85, 170, 255)
    magenta = (255, 0, 85, 255)
    gold = (255, 255, 85, 255)
    cyan = (85, 255, 255, 255)

    # Floor / Island number
    draw_pixel_text(scr, f"{room_num:02d}", 4, 206, gold, scale=2, shadow=(170, 0, 85, 255))

    # Lives (mini hero + count)
    scr.alpha_composite(hud["icon_hero"], (32, 208))
    draw_pixel_text(scr, str(lives), 46, 209, white, scale=2, shadow=(85, 0, 85, 255))

    # Hearts collected
    scr.alpha_composite(hud["icon_heart"], (60, 208))
    draw_pixel_text(scr, f"{hearts_got}/{hearts_total}", 75, 211, white, scale=1, shadow=magenta)

    # Shots (mini egg-shot + count)
    scr.alpha_composite(hud["icon_shot"], (99, 208))
    draw_pixel_text(scr, str(shots), 114, 209, white, scale=2, shadow=magenta)

    # Right PW / Tool frame (echoing Lolo's iconic white+magenta PW box!)
    d.rectangle([134, 203, 196, 224], fill=(0, 0, 0, 255), outline=white)
    d.rectangle([135, 204, 195, 223], fill=(0, 0, 0, 255), outline=magenta)
    if exit_open:
        draw_pixel_text(scr, "EXIT", 136, 209, (85, 255, 85, 255), scale=2, align="center", box_w=58)
    elif beacon_ready:
        draw_pixel_text(scr, "OPEN", 136, 209, gold, scale=2, align="center", box_w=58)
    elif tool:
        icon_name = f"icon_{tool}"
        scr.alpha_composite(hud[icon_name], (138, 208))
        draw_pixel_text(scr, "PW", 152, 205, pink, scale=1)
        short = {"bridge": "BRDG", "hammer": "HMR", "turn": "TURN"}[tool]
        draw_pixel_text(scr, short, 152, 213, white, scale=1)
    else:
        draw_pixel_text(scr, "PW", 138, 209, pink, scale=1)
        draw_pixel_text(scr, "NONE", 152, 209, cyan, scale=1)

    return scr


def build_sprite_sheet(
    tiles: Dict[str, Image.Image],
    actors: Dict[str, Image.Image],
    hud: Dict[str, Image.Image],
) -> Image.Image:
    scale = 4
    pad = 14
    cell_w = 18 * scale + 36
    cell_h = 18 * scale + 24

    tile_items = list(tiles.items())
    actor_items = list(actors.items())
    hud_items = list(hud.items())

    cols = 8
    tile_rows = (len(tile_items) + cols - 1) // cols
    actor_rows = (len(actor_items) + cols - 1) // cols

    # Tiling check row (3x3 patches for 6 key terrain sets)
    tiling_h = 3 * 18 * 2 + 44
    hud_h = 12 * scale + 38

    sheet_w = max(pad * 2 + cols * cell_w, pad * 2 + 6 * (3 * 18 * 2 + 18))
    sheet_h = (
        46
        + tile_rows * cell_h
        + 28
        + tiling_h
        + 36
        + actor_rows * (cell_h + 36)
        + 36
        + hud_h
        + pad
    )

    sheet = Image.new("RGBA", (sheet_w, sheet_h), (24, 20, 32, 255))
    d = ImageDraw.Draw(sheet)
    try:
        font = ImageFont.truetype("/System/Library/Fonts/Menlo.ttc", 11)
        font_h = ImageFont.truetype("/System/Library/Fonts/Menlo.ttc", 15)
    except OSError:
        font = ImageFont.load_default()
        font_h = font

    y = 14
    d.text((pad, y), "PEBLOLO  —  LOLO-STYLE 18x18 TILES (4x, exact Pebble 64-color RGB222)", fill=(255, 255, 170, 255), font=font_h)
    y += 28

    floor_big = tiles["floor"].resize((18 * scale, 18 * scale), Image.NEAREST)
    water_big = tiles["water_0"].resize((18 * scale, 18 * scale), Image.NEAREST)

    for idx, (name, im) in enumerate(tile_items):
        r, c = divmod(idx, cols)
        cx = pad + c * cell_w + (cell_w - 18 * scale) // 2
        cy = y + r * cell_h
        if name in ("boulder", "bush", "heart", "heart_charged", "block", "block_lit",
                    "relay_off", "relay_on", "chest_closed", "chest_open",
                    "exit_closed", "exit_open", "gate_n", "gate_e", "gate_s", "gate_w"):
            sheet.alpha_composite(floor_big, (cx, cy))
        elif name in ("bridge_h", "bridge_v"):
            sheet.alpha_composite(water_big, (cx, cy))
        big = im.resize((18 * scale, 18 * scale), Image.NEAREST)
        sheet.alpha_composite(big, (cx, cy))
        d.text((cx, cy + 18 * scale + 3), name, fill=(220, 220, 230, 255), font=font)

    y += tile_rows * cell_h + 14
    d.text((pad, y), "3x3 TILING CHECK (2x zoom): floor / wall+shadow / water / lava / sand / grass", fill=(85, 255, 255, 255), font=font_h)
    y += 26

    patches = ["floor", "wall_shadow", "water_0", "lava_0", "sand", "grass"]
    pw = 3 * 18 * 2
    gap = 18
    for i, pkey in enumerate(patches):
        px0 = pad + i * (pw + gap)
        patch = Image.new("RGBA", (54, 54), (0, 0, 0, 255))
        for rr in range(3):
            for cc in range(3):
                if pkey == "wall_shadow":
                    if rr == 0 or cc == 0:
                        t_key = "wall_outer_side" if (cc == 0 and rr > 0) else "wall_outer"
                        patch.alpha_composite(tiles[t_key], (cc * 18, rr * 18))
                    else:
                        patch.alpha_composite(tiles["floor"], (cc * 18, rr * 18))
                        draw_wall_shadow(patch, cc * 18, rr * 18, left=(cc == 1), top=(rr == 1))
                else:
                    tk = pkey
                    if pkey == "water_0" and (rr + cc) % 2:
                        tk = "water_1"
                    if pkey == "lava_0" and (rr + cc) % 2:
                        tk = "lava_1"
                    patch.alpha_composite(tiles[tk], (cc * 18, rr * 18))
        sheet.alpha_composite(patch.resize((pw, pw), Image.NEAREST), (px0, y))
        d.text((px0, y + pw + 3), pkey, fill=(220, 220, 230, 255), font=font)

    y += tiling_h
    d.text((pad, y), "18x18 ACTORS (4x) — brick floor preview + neutral light swatch", fill=(255, 170, 255, 255), font=font_h)
    y += 28

    half_s = 2
    for idx, (name, im) in enumerate(actor_items):
        r, c = divmod(idx, cols)
        cx = pad + c * cell_w + (cell_w - 18 * scale) // 2
        cy = y + r * (cell_h + 36)
        # Main preview on brick floor
        sheet.alpha_composite(floor_big, (cx, cy))
        sheet.alpha_composite(im.resize((18 * scale, 18 * scale), Image.NEAREST), (cx, cy))
        # Small light-swatch silhouette check underneath
        swatch = Image.new("RGBA", (18, 18), (220, 220, 220, 255))
        swatch.alpha_composite(im)
        sheet.alpha_composite(swatch.resize((18 * half_s, 18 * half_s), Image.NEAREST), (cx, cy + 18 * scale + 2))
        d.text((cx, cy + 18 * scale + 40), name, fill=(220, 220, 230, 255), font=font)

    y += actor_rows * (cell_h + 36) + 14
    d.text((pad, y), "12x12 HUD ICONS (4x)", fill=(255, 255, 85, 255), font=font_h)
    y += 26
    for idx, (name, im) in enumerate(hud_items):
        cx = pad + idx * (cell_w + 10)
        d.rectangle([cx - 2, y - 2, cx + 12 * scale + 2, y + 12 * scale + 2], fill=(0, 0, 0, 255), outline=(85, 85, 85, 255))
        sheet.alpha_composite(im.resize((12 * scale, 12 * scale), Image.NEAREST), (cx, y))
        d.text((cx, y + 12 * scale + 5), name, fill=(220, 220, 230, 255), font=font)

    return sheet


def build_room_mockups(
    tiles: Dict[str, Image.Image],
    actors: Dict[str, Image.Image],
    hud: Dict[str, Image.Image],
    rooms: List[Dict[str, object]],
) -> Image.Image:
    # Rooms 1, 5, 8, 11 (1-indexed)
    specs = [
        {
            "idx": 0,
            "label": "Room 01: Tideglass Bay (baseline room)",
            "hearts_got": 1, "hearts_total": 3, "shots": 0, "tool": None,
            "overlays": [],
        },
        {
            "idx": 4,
            "label": "Room 05: Shellshore (Sentry + Egg raft)",
            "hearts_got": 1, "hearts_total": 2, "shots": 2, "tool": None,
            "overlays": [
                (5, 5, "actors", "egg"),
                (5, 6, "actors", "egg_crack"),
                (5, 3, "actors", "bolt_hero"),
            ],
        },
        {
            "idx": 7,
            "label": "Room 08: Twin Moons (Emerald blocks + Relays)",
            "hearts_got": 2, "hearts_total": 2, "shots": 0, "tool": "bridge",
            "beacon_ready": True,
            "overlays": [
                (3, 3, "tiles", "block_lit"),
                (3, 7, "tiles", "block_lit"),
            ],
        },
        {
            "idx": 10,
            "label": "Room 11: Glass Garden (Alma + awake Skull + Exit Open)",
            "hearts_got": 2, "hearts_total": 2, "shots": 0, "tool": "hammer",
            "hunter_awake": True, "exit_open": True,
            "overlays": [],
        },
    ]

    renders = []
    for sp in specs:
        rm = rooms[sp["idx"]]
        im = render_room(
            tiles, actors, hud, rm["rows"], sp["idx"] + 1,
            hearts_got=sp["hearts_got"],
            hearts_total=sp["hearts_total"],
            shots=sp["shots"],
            tool=sp["tool"],
            beacon_ready=sp.get("beacon_ready", False),
            exit_open=sp.get("exit_open", False),
            hunter_awake=sp.get("hunter_awake", False),
            extra_overlays=sp["overlays"],
        )
        renders.append((sp["label"], im))

    scale = 2
    pad = 16
    w = pad * 3 + SCREEN_W * scale * 2
    h = 44 + (SCREEN_H * scale + 28) * 2 + SCREEN_H + 46
    out = Image.new("RGBA", (w, h), (24, 20, 32, 255))
    d = ImageDraw.Draw(out)
    try:
        font = ImageFont.truetype("/System/Library/Fonts/Menlo.ttc", 12)
        font_h = ImageFont.truetype("/System/Library/Fonts/Menlo.ttc", 16)
    except OSError:
        font = ImageFont.load_default()
        font_h = font

    d.text((pad, 12), "PEBLOLO  —  PEBBLE TIME 2 (200x228) ROOM MOCKUPS  (2x grid + 1x native strip)", fill=(255, 255, 170, 255), font=font_h)

    for i, (label, im) in enumerate(renders):
        r, c = divmod(i, 2)
        x = pad + c * (SCREEN_W * scale + pad)
        y = 44 + r * (SCREEN_H * scale + 28)
        d.text((x, y), label, fill=(220, 220, 230, 255), font=font)
        big = im.resize((SCREEN_W * scale, SCREEN_H * scale), Image.NEAREST)
        out.alpha_composite(big, (x, y + 18))

    # 1x native size strip
    ny = 44 + (SCREEN_H * scale + 28) * 2 + 6
    d.text((pad, ny), "1x NATIVE WATCH SIZE (200x228 actual pixels):", fill=(85, 255, 255, 255), font=font)
    for i, (_label, im) in enumerate(renders):
        out.alpha_composite(im, (pad + i * (SCREEN_W + 6), ny + 20))

    return out


# Chunky rounded Lolo-inspired 5x7 block glyphs for the PEBLOLO title logo
LOGO_GLYPHS = {
    "P": [
        "11110",
        "11111",
        "11011",
        "11111",
        "11110",
        "11000",
        "11000",
    ],
    "E": [
        "11111",
        "11111",
        "11000",
        "11110",
        "11000",
        "11111",
        "11111",
    ],
    "B": [
        "11110",
        "11011",
        "11011",
        "11110",
        "11011",
        "11011",
        "11110",
    ],
    "L": [
        "11000",
        "11000",
        "11000",
        "11000",
        "11000",
        "11111",
        "11111",
    ],
    "O": [
        "01110",
        "11111",
        "11011",
        "11011",
        "11011",
        "11111",
        "01110",
    ],
}


def draw_title_logo(img: Image.Image, text: str, start_x: int, start_y: int, px_s: int = 4) -> None:
    d = ImageDraw.Draw(img)
    black = (0, 0, 0, 255)
    peach = (255, 170, 85, 255)
    cream = (255, 255, 170, 255)
    brown = (170, 85, 0, 255)

    adv = 5 * px_s + 5
    # Pass 1: thick black outline + drop shadow
    for i, ch in enumerate(text):
        g = LOGO_GLYPHS[ch]
        ox = start_x + i * adv
        for ry, row in enumerate(g):
            for rx, bit in enumerate(row):
                if bit != "1":
                    continue
                x0 = ox + rx * px_s
                y0 = start_y + ry * px_s
                d.rectangle([x0 - 2, y0 - 2, x0 + px_s + 2, y0 + px_s + 3], fill=black)
    # Pass 2: inner peach fill, cream top highlight, brown bottom bevel
    for i, ch in enumerate(text):
        g = LOGO_GLYPHS[ch]
        ox = start_x + i * adv
        for ry, row in enumerate(g):
            for rx, bit in enumerate(row):
                if bit != "1":
                    continue
                x0 = ox + rx * px_s
                y0 = start_y + ry * px_s
                fill = cream if ry == 0 else (brown if ry == 6 else peach)
                d.rectangle([x0, y0, x0 + px_s - 1, y0 + px_s - 1], fill=fill)


def build_title_screen(
    tiles: Dict[str, Image.Image],
    actors: Dict[str, Image.Image],
) -> Image.Image:
    scr = Image.new("RGBA", (SCREEN_W, SCREEN_H), (85, 170, 255, 255))
    d = ImageDraw.Draw(scr)

    # Fluffy NES white clouds behind the lower half of the logo (more sky above!)
    clouds = [
        (-8, 28, 52, 62),
        (22, 22, 86, 62),
        (72, 20, 146, 62),
        (134, 24, 188, 62),
        (168, 30, 214, 66),
        (-10, 48, 210, 108),
    ]
    for box in clouds:
        d.ellipse(box, fill=(255, 255, 255, 255))

    # Small subtitle banner sitting cleanly in the blue sky above the clouds
    draw_pixel_text(scr, "ADVENTURES OF", 0, 10, (255, 255, 255, 255), scale=2, align="center", box_w=SCREEN_W, shadow=(0, 0, 0, 255))

    # Chunky peach-orange PEBLOLO logo with thick black outline
    draw_title_logo(scr, "PEBLOLO", 14, 38, px_s=4)

    # Sparkling NES water wave strip right under logo
    for col in range(0, SCREEN_W, 18):
        scr.alpha_composite(tiles["water_0" if (col // 18) % 2 == 0 else "water_1"], (col, 86))
    d.line([0, 86, SCREEN_W - 1, 86], fill=(255, 255, 255, 255))
    d.line([0, 104, SCREEN_W - 1, 104], fill=(0, 0, 0, 255))

    # Mini Lolo brick-floor stage diorama
    for col in range(0, 12):
        for row in range(0, 3):
            scr.alpha_composite(tiles["floor"], (col * 18 - 8, 105 + row * 18))
    d.rectangle([0, 159, SCREEN_W - 1, SCREEN_H - 1], fill=(0, 0, 0, 255))
    d.line([0, 159, SCREEN_W - 1, 159], fill=(255, 170, 85, 255))

    # Cute stage actors
    scr.alpha_composite(tiles["bush"], (8, 122))
    scr.alpha_composite(tiles["heart"], (36, 122))
    scr.alpha_composite(actors["hero_s"], (91, 120))
    scr.alpha_composite(tiles["chest_closed"], (146, 122))
    scr.alpha_composite(actors["snakey_l"], (170, 122))

    # Island selector & button in clean NES magenta/white style
    draw_pixel_text(scr, "< ISLAND 01 / 12 >", 0, 166, (85, 255, 255, 255), scale=1, align="center", box_w=SCREEN_W)
    draw_pixel_text(scr, "TIDEGLASS BAY", 0, 177, (255, 255, 170, 255), scale=2, align="center", box_w=SCREEN_W, shadow=(170, 0, 85, 255))

    # Bold NES white+magenta button
    d.rectangle([24, 195, 175, 222], fill=(255, 255, 255, 255), outline=(0, 0, 0, 255))
    d.rectangle([26, 197, 173, 220], fill=(255, 0, 85, 255), outline=(255, 255, 255, 255))
    draw_pixel_text(scr, "SELECT TO LAND", 26, 204, (255, 255, 255, 255), scale=2, align="center", box_w=147)

    return scr


def build_pause_screen(
    tiles: Dict[str, Image.Image],
    actors: Dict[str, Image.Image],
) -> Image.Image:
    scr = Image.new("RGBA", (SCREEN_W, SCREEN_H), (0, 0, 0, 255))
    d = ImageDraw.Draw(scr)

    # Full beveled golden-tan Lolo border around pause menu
    for c in range(11):
        scr.alpha_composite(tiles["wall_outer"], (FIELD_X + c * TILE, FIELD_Y))
        scr.alpha_composite(tiles["wall_outer"], (FIELD_X + c * TILE, SCREEN_H - TILE - 1))
    for r in range(1, 11):
        y = FIELD_Y + r * TILE
        scr.alpha_composite(tiles["wall_outer_side"], (FIELD_X, y))
        scr.alpha_composite(tiles["wall_outer_side"], (FIELD_X + 10 * TILE, y))
    # Fill tiny 10px seam between row 10 and bottom border
    scr.alpha_composite(tiles["wall_outer_side"].crop((0, 0, TILE, 10)), (FIELD_X, FIELD_Y + 11 * TILE))
    scr.alpha_composite(tiles["wall_outer_side"].crop((0, 0, TILE, 10)), (FIELD_X + 10 * TILE, FIELD_Y + 11 * TILE))

    # Inner dark frame
    d.rectangle([19, 19, 180, SCREEN_H - TILE - 2], fill=(0, 0, 0, 255))

    draw_pixel_text(scr, "PAUSED", 19, 30, (255, 85, 170, 255), scale=2, align="center", box_w=161)
    draw_pixel_text(scr, "TIDEGLASS BAY", 19, 48, (255, 255, 170, 255), scale=1, align="center", box_w=161)
    d.line([28, 60, 171, 60], fill=(255, 170, 85, 255))

    choices = ["RESUME", "HINT", "CYCLE TOOL", "RESTART", "ISLANDS"]
    for i, label in enumerate(choices):
        y = 72 + i * 24
        if i == 0:
            d.rectangle([30, y - 3, 169, y + 17], fill=(255, 255, 255, 255))
            d.rectangle([32, y - 1, 167, y + 15], fill=(255, 0, 85, 255))
            scr.alpha_composite(actors["hero_e"], (33, y - 2))
            draw_pixel_text(scr, label, 54, y + 3, (255, 255, 255, 255), scale=2)
        else:
            draw_pixel_text(scr, label, 30, y + 3, (255, 255, 255, 255), scale=2, align="center", box_w=140)

    d.line([28, 194, 171, 194], fill=(170, 85, 0, 255))
    draw_pixel_text(scr, "BACK TO RESUME", 19, 198, (85, 255, 255, 255), scale=1, align="center", box_w=161)
    return scr


def build_title_and_menus(
    tiles: Dict[str, Image.Image],
    actors: Dict[str, Image.Image],
) -> Image.Image:
    title = build_title_screen(tiles, actors)
    pause = build_pause_screen(tiles, actors)

    scale = 3
    pad = 18
    w = pad * 3 + SCREEN_W * scale * 2
    h = 46 + SCREEN_H * scale + pad
    out = Image.new("RGBA", (w, h), (24, 20, 32, 255))
    d = ImageDraw.Draw(out)
    try:
        font = ImageFont.truetype("/System/Library/Fonts/Menlo.ttc", 14)
    except OSError:
        font = ImageFont.load_default()

    d.text((pad, 14), "HARBOR / TITLE SCREEN (3x, 200x228)", fill=(255, 255, 170, 255), font=font)
    out.alpha_composite(title.resize((SCREEN_W * scale, SCREEN_H * scale), Image.NEAREST), (pad, 40))

    px = pad * 2 + SCREEN_W * scale
    d.text((px, 14), "PAUSE SCREEN (3x, 200x228)", fill=(255, 170, 255, 255), font=font)
    out.alpha_composite(pause.resize((SCREEN_W * scale, SCREEN_H * scale), Image.NEAREST), (px, 40))
    return out


def build_expansion_showcase(
    tiles: Dict[str, Image.Image],
    actors: Dict[str, Image.Image],
    hud: Dict[str, Image.Image],
    rooms: List[Dict[str, object]],
) -> Image.Image:
    specs = [
        {
            "idx": 12,
            "label": "Room 13: Snail & Gorgon (Snakey + Medusa + Sword)",
            "hearts_got": 1, "hearts_total": 3, "shots": 1, "tool": None,
            "overlays": [
                (7, 5, "actors", "sword_n"),
                (6, 5, "actors", "egg"),
                (4, 8, "tiles", "bridge_crack2"),
            ],
        },
        {
            "idx": 13,
            "label": "Room 14: Current Drift (East current + Egg raft)",
            "hearts_got": 1, "hearts_total": 3, "shots": 1, "tool": None,
            "overlays": [
                (5, 6, "actors", "egg"),
                (5, 6, "actors", "hero_e"),
            ],
        },
        {
            "idx": 14,
            "label": "Room 15: Hall of Blades (Don Medusa + Leeper + Rocky)",
            "hearts_got": 1, "hearts_total": 2, "shots": 0, "tool": None,
            "overlays": [
                (2, 4, "actors", "sword_s"),
                (5, 4, "actors", "leeper_sleep"),
            ],
        },
    ]

    renders = []
    for sp in specs:
        rm = rooms[sp["idx"]]
        im = render_room(
            tiles, actors, hud, rm["rows"], sp["idx"] + 1,
            hearts_got=sp["hearts_got"],
            hearts_total=sp["hearts_total"],
            shots=sp["shots"],
            tool=sp["tool"],
            extra_overlays=sp["overlays"],
        )
        renders.append((sp["label"], im))

    scale = 2
    pad = 14
    cw = SCREEN_W * scale
    ch = SCREEN_H * scale
    out_w = pad * 4 + cw * 3
    out_h = 46 + ch + 30 + SCREEN_H + 40
    out = Image.new("RGBA", (out_w, out_h), (24, 20, 32, 255))
    d = ImageDraw.Draw(out)
    try:
        font = ImageFont.truetype("/System/Library/Fonts/Menlo.ttc", 11)
        font_h = ImageFont.truetype("/System/Library/Fonts/Menlo.ttc", 15)
    except OSError:
        font = ImageFont.load_default()
        font_h = font

    d.text(
        (pad, 12),
        "PEBLOLO  —  NEW LOLO ROOMS 13-15 (Snakey, Medusa, Don Medusa, Swords, Leeper, Rocky, Currents, Cracked Bridges)",
        fill=(255, 255, 170, 255),
        font=font_h,
    )
    for i, (label, im) in enumerate(renders):
        x = pad + i * (cw + pad)
        d.text((x, 42), label, fill=(220, 220, 230, 255), font=font)
        out.alpha_composite(im.resize((cw, ch), Image.NEAREST), (x, 60))

    ny = 60 + ch + 14
    d.text((pad, ny), "1x NATIVE WATCH SIZE (200x228):", fill=(85, 255, 255, 255), font=font)
    for i, (_label, im) in enumerate(renders):
        out.alpha_composite(im, (pad + i * (SCREEN_W + 10), ny + 20))
    return out


def main() -> int:
    print("Validating pixel-art grid sources...")
    tiles = load_set(ART_DIR / "tiles.json", (18, 18))
    actors = load_set(ART_DIR / "actors.json", (18, 18))
    hud = load_set(ART_DIR / "hud.json", (12, 12))
    rooms = parse_rooms_c(ROOMS_C)
    print(f"Parsed {len(rooms)} rooms from {ROOMS_C.name}.")

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    sheet = build_sprite_sheet(tiles, actors, hud)
    mockups = build_room_mockups(tiles, actors, hud, rooms)
    menus = build_title_and_menus(tiles, actors)
    expansion = build_expansion_showcase(tiles, actors, hud, rooms)

    files = {
        "sprite_sheet.png": sheet,
        "room_mockups.png": mockups,
        "title_and_menus.png": menus,
        "lolo_expansion_showcase.png": expansion,
    }
    for name, img in files.items():
        dest = OUT_DIR / name
        img.save(dest, "PNG")
        print(f"WROTE {dest} ({img.size[0]}x{img.size[1]})")
        if ARTIFACT_DIR.is_dir():
            adest = ARTIFACT_DIR / name
            shutil.copy2(dest, adest)
            print(f"COPIED {adest}")

    return 0


if __name__ == "__main__":
    sys.exit(main())
