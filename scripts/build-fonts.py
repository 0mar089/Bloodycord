#!/usr/bin/env python3
"""Builds the fonts that Bloodycord embeds, in assets/fonts.

Usage: python3 scripts/build-fonts.py icons
       python3 scripts/build-fonts.py text DMSans[opsz,wght].ttf DMSans-Italic[opsz,wght].ttf

icons: draws the glyphs of assets/icons and the few below in a 24-unit square, traces them and
       writes BloodycordIcons.ttf. THIRD-PARTY-NOTICES.md says where each group comes from.
text:  cuts the DM Sans variable fonts (OFL) into one file per weight.
Needs pycairo, PyGObject with librsvg, and libharfbuzz-subset 6 or later.
"""
import ctypes, math, multiprocessing, pathlib, struct, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "assets/fonts"

# name: (shapes that are filled, shapes cut out of them). `s` marks a stroked shape.
def s(d, w=2.0): return f'<path d="{d}" fill="none" stroke="#fff" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
def f(d): return f'<path d="{d}" fill="#fff"/>'
def o(x, y, r): return f'<circle cx="{x}" cy="{y}" r="{r}" fill="#fff"/>'
def r(x, y, w, h, q): return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{q}" fill="#fff"/>'

FILLED = {
    "Home": (f("M10.700 2.500a2 2 0 0 1 2.600 0l7.500 6.300A2 2 0 0 1 21.500 10.300V19.500a2 2 0 0 1-2 2h-15a2 2 0 0 1-2-2V10.300A2 2 0 0 1 3.200 8.800Z"), f("M9.500 21.500V15a1.500 1.500 0 0 1 1.500-1.500h2a1.500 1.500 0 0 1 1.500 1.500v6.500Z")),
    "Gift": (r(2, 7, 20, 5, 1.5) + f("M3.500 13.500h7.500V22H5.500a2 2 0 0 1-2-2ZM13 13.500h7.500V20a2 2 0 0 1-2 2H13Z") + s("M12 7C10.500 3.500 9 2.300 7.500 2.300a2.300 2.300 0 0 0 0 4.700ZM12 7c1.500-3.500 3-4.700 4.500-4.700a2.300 2.300 0 0 1 0 4.700Z", 1.9), s("M12 7.500V11.500", 1.6)),
    "Monitor": (r(2, 3, 20, 14, 3) + s("M8 21h8M12 17v4", 2.2), r(4.5, 5.5, 15, 9, 1)),
}
# Lucide outlines, 24-unit paths with a 2-unit stroke.
STROKED = {
    "ChevronUp": "M18 15l-6-6-6 6",
    "Sliders": "M4 6h8M18 6h2M4 12h2M12 12h8M4 18h9M19 18h1M15 4v4M9 10v4M16 16v4",
    "List": "M3 5h.01M3 12h.01M3 19h.01M8 5h13M8 12h13M8 19h13", "Format": "M12 4v16M4 7V5a1 1 0 0 1 1-1h14a1 1 0 0 1 1 1v2M9 20h6",
}


# Glyph: file in assets/icons. They come from Yapfast; THIRD-PARTY-NOTICES.md says who drew them.
IMPORTED = dict(pair.split(":") for pair in """
Accessibility:accessibility Announcement:megaphone ArrowDown:arrow-down ArrowLeft:arrow-left ArrowRight:arrow-right ArrowUp:arrow-up At:at-sign
Ban:ban Bell:bell BellOff:bell-off Bold:bold Brush:brush Calendar:calendar-filled Camera:video Check:check ChevronDown:chevron-down
ChevronLeft:chevron-left ChevronRight:chevron-right CirclePlus:circle-plus Clock:clock Close:x Code:code Compass:community Copy:copy Crown:crown Delete:trash-2
Download:download Edit:pencil Emoji:smile External:external-link EyeOff:eye-off File:file Folder:folder Forum:message-square-text Forward:forward
Gamepad:gamepad Gem:gem Gif:gif Globe:globe Hangup:phone-off Hash:hash Headphones:headphones HeadphonesOff:headphone-off Help:help-circle IdCard:id-filled
Image:image Inbox:inbox Info:circle-info-filled Italic:italic Keyboard:keyboard Link:link Lock:lock LogOut:log-out Members:users Message:message-circle MessagePlus:message-circle-plus Mic:mic MicOff:mic-off Moon:moon More:ellipsis MoreVertical:ellipsis-vertical Music:music Palette:palette
Phone:phone Pin:pin PinOff:pin-off Play:play Plus:plus Puzzle:plugins React:smile-plus Refresh:refresh-cw Reply:reply Rules:rules ScreenShare:screen-share Search:search Send:send-horizontal Settings:settings Shield:shield Shop:shop Signal:trending-up Sparkles:sparkles Spoiler:eye SquarePen:square-pen Stage:stage Star:star-filled Sticker:sticker Strike:strikethrough Sun:sun Thread:thread Trophy:trophy Tv:tv Unread:mark-read User:user UserCheck:user-check UserCircle:user-circle UserPen:user-pen UserPlus:user-plus UserX:user-x Verified:verified Volume:volume-2 VolumeOff:volume-x Warning:triangle-alert
""".split())


SIZE = 960
def coverage(layers):
    import cairo, gi
    gi.require_version("Rsvg", "2.0")
    from gi.repository import Rsvg
    surface = cairo.ImageSurface(cairo.FORMAT_A8, SIZE, SIZE)
    ctx = cairo.Context(surface)
    for i, body in enumerate(layers):
        if not body: continue
        ctx.set_operator(cairo.OPERATOR_DEST_OUT if i == 1 else cairo.OPERATOR_OVER)
        svg = body if body.startswith("<svg") else f'<svg xmlns="http://www.w3.org/2000/svg" width="{SIZE}" height="{SIZE}" viewBox="0 0 24 24">{body}</svg>'
        layer = cairo.ImageSurface(cairo.FORMAT_ARGB32, SIZE, SIZE)
        box = Rsvg.Rectangle(); box.x = box.y = 0; box.width = box.height = SIZE
        Rsvg.Handle.new_from_data(svg.encode()).render_document(cairo.Context(layer), box)
        ctx.set_source_surface(layer); ctx.paint()
    surface.flush()
    return bytes(surface.get_data()), surface.get_stride()


def trace(data, stride):
    """Marching squares at half coverage. Returns closed outlines in pixels, ink on the right."""
    at = lambda x, y: data[y * stride + x] if 0 <= x < SIZE and 0 <= y < SIZE else 0
    cut = lambda a, b: (127.5 - a) / (b - a)
    follow = {}
    for y in range(-1, SIZE):
        row = data[max(y, 0) * stride:(min(y, SIZE - 1) + 2) * stride]
        if not any(row): continue
        for x in range(-1, SIZE):
            a, b, c, d = at(x, y), at(x + 1, y), at(x + 1, y + 1), at(x, y + 1)
            code = (a > 127) | (b > 127) << 1 | (c > 127) << 2 | (d > 127) << 3
            if code in (0, 15): continue
            edge = {"t": (x, y, 0), "r": (x + 1, y, 1), "b": (x, y + 1, 0), "l": (x, y, 1)}
            for start, end in {1: ["lt"], 2: ["tr"], 3: ["lr"], 4: ["rb"], 5: ["lt", "rb"], 6: ["tb"], 7: ["lb"], 8: ["bl"], 9: ["bt"],
                               10: ["tr", "bl"], 11: ["br"], 12: ["rl"], 13: ["rt"], 14: ["tl"]}[code]:
                follow[edge[start]] = edge[end]
    def point(e):
        x, y, down = e
        return (x + .5, y + .5 + cut(at(x, y), at(x, y + 1))) if down else (x + .5 + cut(at(x, y), at(x + 1, y)), y + .5)
    loops = []
    while follow:
        first = e = next(iter(follow)); loop = []
        while e in follow:
            loop.append(point(e)); e = follow.pop(e)
        loops.append(loop)
    return loops


def simplify(loop, slack):
    def cutdown(points):
        (ax, ay), (bx, by) = points[0], points[-1]
        span = math.hypot(bx - ax, by - ay) or 1
        worst, where = 0, 0
        for i in range(1, len(points) - 1):
            px, py = points[i]
            off = abs((bx - ax) * (ay - py) - (ax - px) * (by - ay)) / span if (ax, ay) != (bx, by) else math.hypot(px - ax, py - ay)
            if off > worst: worst, where = off, i
        return cutdown(points[:where + 1])[:-1] + cutdown(points[where:]) if worst > slack else [points[0], points[-1]]
    half = len(loop) // 2
    return cutdown(loop[:half + 1])[:-1] + cutdown(loop[half:] + loop[:1])[:-1]


def write_font(path, family, glyphs):
    """A TrueType font with straight outlines. `glyphs` holds (code, contours); the em is 960 units."""
    em = SIZE
    glyf, loca, advances = b"", [0, 0], [(em, 0)]
    most_points = most_contours = 0
    for _, contours in glyphs:
        pts = [p for c in contours for p in c]
        xs, ys = [p[0] for p in pts], [p[1] for p in pts]
        body = struct.pack(">hhhhh", len(contours), min(xs), min(ys), max(xs), max(ys))
        end = -1
        for c in contours:
            end += len(c); body += struct.pack(">H", end)
        body += struct.pack(">H", 0) + b"\x01" * len(pts)
        for axis in (0, 1):
            last = 0
            for p in pts:
                body += struct.pack(">h", p[axis] - last); last = p[axis]
        body += b"\0" * (-len(body) % 4)
        glyf += body; loca.append(len(glyf)); advances.append((em, min(xs)))
        most_points, most_contours = max(most_points, len(pts)), max(most_contours, len(contours))
    n = len(glyphs) + 1
    first, last = glyphs[0][0], glyphs[-1][0]
    names = b"".join(t.encode("utf-16-be") for t in (family, "Regular", family, family.replace(" ", "")))
    records, at = b"", 0
    for ident, text in ((1, family), (2, "Regular"), (4, family), (6, family.replace(" ", ""))):
        size = len(text) * 2; records += struct.pack(">HHHHHH", 3, 1, 0x409, ident, size, at); at += size
    segment = struct.pack(">HHHHHHH", 4, 32, 0, 4, 4, 1, 0) + struct.pack(">HHHHHHHHH", last, 0xffff, 0, first, 0xffff, (1 - first) & 0xffff, 1, 0, 0)
    tables = {
        b"OS/2": struct.pack(">HhHHHhhhhhhhhhhh10sIIII4sHHHhhhHHIIhhHHH", 4, em, 400, 5, 0, *[0] * 11, b"\0" * 10, 0, 0, 0, 0, b"BLDY", 0x40, first, last, em, 0, 0, em, 0, 1, 0, em, em, 0, 32, 1),
        b"cmap": struct.pack(">HHHHI", 0, 1, 3, 1, 12) + segment,
        b"glyf": glyf,
        b"head": struct.pack(">IIIIHHqqhhhhHHhhh", 0x10000, 0x10000, 0, 0x5f0f3cf5, 3, em, 0, 0, 0, 0, em, em, 0, 8, 2, 1, 0),
        b"hhea": struct.pack(">IhhhHhhhhhhhhhhhH", 0x10000, em, 0, 0, em, 0, 0, em, 1, 0, 0, 0, 0, 0, 0, 0, n),
        b"hmtx": b"".join(struct.pack(">Hh", *a) for a in advances),
        b"loca": b"".join(struct.pack(">I", v) for v in loca),
        b"maxp": struct.pack(">IHHHHHHHHHHHHHH", 0x10000, n, most_points, most_contours, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0),
        b"name": struct.pack(">HHH", 0, 4, 6 + len(records)) + records + names,
        b"post": struct.pack(">IIhhIIIII", 0x30000, 0, 0, 0, 1, 0, 0, 0, 0),
    }
    def total(data): return sum(struct.unpack(f">{(len(data) + 3) // 4}I", data + b"\0" * (-len(data) % 4))) & 0xffffffff
    k = int(math.log2(len(tables)))
    head = struct.pack(">IHHHH", 0x10000, len(tables), 16 << k, k, len(tables) * 16 - (16 << k))
    at, index, body = len(head) + 16 * len(tables), b"", b""
    for tag, data in sorted(tables.items()):
        index += struct.pack(">4sIII", tag, total(data), at + len(body), len(data))
        if tag == b"head": head_at = at + len(body)
        body += data + b"\0" * (-len(data) % 4)
    font = bytearray(head + index + body)
    struct.pack_into(">I", font, head_at + 8, (0xb1b0afba - total(bytes(font))) & 0xffffffff)
    path.write_bytes(font)


def outline(name):
    layers = [(ROOT / "assets/icons" / f"{IMPORTED[name]}.svg").read_text().replace("currentColor", "#fff")] if name in IMPORTED else [s(STROKED[name])] if name in STROKED else FILLED[name]
    contours = []
    for loop in trace(*coverage(layers)):
        points = [(round(x), round(SIZE - y)) for x, y in simplify(loop, 0.35)]
        if len(points) > 2: contours.append(points)
    return contours


def icons():
    names = sorted({*FILLED, *STROKED, *IMPORTED})
    with multiprocessing.Pool() as pool: glyphs = [(0xe000 + i, c) for i, c in enumerate(pool.map(outline, names))]
    write_font(OUT / "BloodycordIcons.ttf", "Bloodycord Icons", glyphs)
    (ROOT / "src/ui/icons_data.blood").write_text(f"""/// Generated by scripts/build-fonts.py. Do not edit.
namespace bloodycord

/// In the order of the glyphs in assets/fonts/BloodycordIcons.ttf, from U+E000.
@derive(Copy, Eq, Show)
pub enum Icon {{ {", ".join(names)} }}

fn icon_glyph(which: Icon) -> str {{
    match which {{
{chr(10).join(f'        .{n} => "{chr(92)}u{{{0xe000 + i:x}}}"' for i, n in enumerate(names))}
    }}
}}
""")
    print(len(names), "icons,", (OUT / "BloodycordIcons.ttf").stat().st_size, "bytes")


def instance(source, target, axes):
    hb, sub = ctypes.CDLL("libharfbuzz.so.0"), ctypes.CDLL("libharfbuzz-subset.so.0")
    P = ctypes.c_void_p
    for lib, name in ((hb, "hb_blob_create_from_file_or_fail"), (hb, "hb_face_create"), (hb, "hb_face_reference_blob"), (sub, "hb_subset_input_create_or_fail"), (sub, "hb_subset_or_fail")):
        getattr(lib, name).restype = P
    hb.hb_blob_get_data.restype = P
    face = P(hb.hb_face_create(P(hb.hb_blob_create_from_file_or_fail(str(source).encode())), 0))
    how = P(sub.hb_subset_input_create_or_fail())
    sub.hb_subset_input_keep_everything(how)
    for tag, value in axes.items():
        if not sub.hb_subset_input_pin_axis_location(how, face, struct.unpack(">I", tag.encode())[0], ctypes.c_float(value)): sys.exit(f"no axis {tag}")
    made = sub.hb_subset_or_fail(face, how)
    if not made: sys.exit(f"could not cut {target}")
    blob, size = P(hb.hb_face_reference_blob(P(made))), ctypes.c_uint()
    data = hb.hb_blob_get_data(blob, ctypes.byref(size))
    target.write_bytes(ctypes.string_at(data, size.value))
    print(target.name, size.value, "bytes")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    if sys.argv[1:] == ["icons"]: icons()
    elif len(sys.argv) == 4 and sys.argv[1] == "text":
        for name, weight in (("Regular", 400), ("Medium", 500), ("SemiBold", 600), ("Bold", 700)):
            instance(sys.argv[2], OUT / f"DMSans-{name}.ttf", {"wght": weight, "opsz": 14})
        instance(sys.argv[3], OUT / "DMSans-Italic.ttf", {"wght": 400, "opsz": 14})
        instance(sys.argv[3], OUT / "DMSans-BoldItalic.ttf", {"wght": 700, "opsz": 14})
    else: sys.exit(__doc__)
