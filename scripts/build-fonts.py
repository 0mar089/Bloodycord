#!/usr/bin/env python3
"""Builds the fonts that Bloodycord embeds, in assets/fonts.

Usage: python3 scripts/build-fonts.py icons
       python3 scripts/build-fonts.py text DMSans[opsz,wght].ttf DMSans-Italic[opsz,wght].ttf

icons: draws the glyphs below in a 24-unit square, traces them and writes BloodycordIcons.ttf.
       Outlined glyphs come from Lucide (ISC); the filled ones are drawn for Bloodycord.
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

SPEAKER = f("M11.6 3.6v16.8a1 1 0 0 1-1.7.7L5.6 17H4a2 2 0 0 1-2-2V9a2 2 0 0 1 2-2h1.600l4.300-4.100a1 1 0 0 1 1.700.7Z")
PERSON = o(12, 7.5, 4.5) + f("M12 13.500c-4.700 0-8 2.500-8 5.700V20a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-.8c0-3.200-3.300-5.700-8-5.700Z")
SIDE = o(9.5, 7.5, 4.3) + f("M9.500 13.300c-4.500 0-7.500 2.400-7.500 5.500V20a1.800 1.800 0 0 0 1.800 1.800h11.400A1.800 1.800 0 0 0 17 20v-1.200c0-3.100-3-5.500-7.500-5.500Z")
MIC = r(8, 1.8, 8, 13.2, 4) + s("M5 11a7 7 0 0 0 14 0M12 18v3.500")
PHONES = s("M3.500 15v-3a8.500 8.500 0 0 1 17 0v3", 2.2) + r(2.4, 13, 5.6, 8.5, 2) + r(16, 13, 5.600, 8.5, 2)
PHONE = f("M7.300 2.500 9.600 7.300a1.600 1.600 0 0 1-.4 1.900L7.600 10.600a14 14 0 0 0 5.800 5.800l1.400-1.600a1.600 1.600 0 0 1 1.900-.4l4.800 2.300a1.500 1.500 0 0 1 .8 1.700l-.6 2.400A1.700 1.700 0 0 1 20 22.100C10 22.100 1.900 14 1.900 4a1.700 1.700 0 0 1 1.300-1.700l2.400-.6a1.500 1.500 0 0 1 1.700.8Z")
BUBBLE = f("M12 2.500c5.500 0 10 4 10 9s-4.500 9-10 9c-1.300 0-2.600-.2-3.800-.7l-4.300 1.900a1 1 0 0 1-1.400-1.200l1.200-3.900A8.600 8.600 0 0 1 2 11.500c0-5 4.500-9 10-9Z")
DOTS = o(7.7, 11.5, 1.25) + o(12, 11.5, 1.25) + o(16.3, 11.5, 1.25)
FACE = o(12, 12, 10)
SMILE = s("M8 14.200c1 1.500 2.400 2.200 4 2.200s3-.7 4-2.200", 1.8) + o(8.700, 9.3, 1.35) + o(15.3, 9.3, 1.35)
SLASH = s("M3 3 21 21", 2.2)
SLASH_GAP = s("M5 1.800 23 19.800", 2.2)
FILLED = {
    "Home": (f("M10.700 2.500a2 2 0 0 1 2.600 0l7.500 6.300A2 2 0 0 1 21.500 10.300V19.500a2 2 0 0 1-2 2h-15a2 2 0 0 1-2-2V10.300A2 2 0 0 1 3.200 8.800Z"), f("M9.500 21.500V15a1.500 1.500 0 0 1 1.500-1.500h2a1.500 1.500 0 0 1 1.500 1.500v6.500Z")),
    "Folder": (f("M4 3.500h4.700a2 2 0 0 1 1.600.8l1.300 1.700H20a2 2 0 0 1 2 2V18.500a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2v-13a2 2 0 0 1 2-2Z"), ""),
    "Volume": (SPEAKER + s("M15.500 8.500a5 5 0 0 1 0 7M18.400 5.600a9 9 0 0 1 0 12.800"), ""),
    "VolumeOff": (SPEAKER + s("M16 9.500l5 5M21 9.500l-5 5"), ""),
    "Stage": (o(12, 11, 3) + f("M12 15c-2.400 0-4 1.400-4 3.300V20a1.500 1.500 0 0 0 1.500 1.500h5A1.500 1.500 0 0 0 16 20v-1.700C16 16.400 14.400 15 12 15Z") + s("M7.200 14a5.700 5.700 0 1 1 9.600 0M4.200 16.500a9.500 9.500 0 1 1 15.600 0"), ""),
    "Announcement": (f("M20.500 3.200a1 1 0 0 1 1.500.9v13.800a1 1 0 0 1-1.500.9L13.500 16H12v4a1.800 1.800 0 0 1-1.800 1.800H8.800A1.800 1.800 0 0 1 7 20v-4H5a3 3 0 0 1-3-3V9a3 3 0 0 1 3-3h8.500Z"), ""),
    "Lock": (r(3.5, 10, 17, 12, 2.500) + s("M7.500 11V7a4.500 4.500 0 0 1 9 0v4", 2.2), o(12, 15.3, 1.500) + s("M12 15.500v2.500", 1.6)),
    "CirclePlus": (o(12, 12, 10), s("M12 7.500v9M7.500 12h9", 2.1)),
    "Gift": (r(2, 7, 20, 5, 1.5) + f("M3.500 13.500h7.500V22H5.500a2 2 0 0 1-2-2ZM13 13.500h7.500V20a2 2 0 0 1-2 2H13Z") + s("M12 7C10.500 3.500 9 2.300 7.500 2.300a2.300 2.300 0 0 0 0 4.700ZM12 7c1.500-3.500 3-4.700 4.500-4.700a2.300 2.300 0 0 1 0 4.700Z", 1.9), s("M12 7.500V11.500", 1.6)),
    "Gif": (r(2, 4, 20, 16, 4), s("M9.700 9.600H8.200a1.800 1.800 0 0 0-1.800 1.800v1.200a1.800 1.800 0 0 0 1.800 1.800h.2a1.500 1.500 0 0 0 1.500-1.500v-.7H8.700M12.700 9.600v4.800M15.500 14.400V9.600h2.700M15.500 12h2.200", 1.6)),
    "Sticker": (f("M6 2.500h12A3.500 3.500 0 0 1 21.500 6v7.500H17a3.500 3.500 0 0 0-3.500 3.500v4.500H6A3.500 3.500 0 0 1 2.500 18V6A3.500 3.500 0 0 1 6 2.500ZM21 15.300 15.300 21V17A1.700 1.700 0 0 1 17 15.300Z"), o(8.500, 9, 1.250) + o(15, 9, 1.250) + s("M8.300 13c.9 1.100 2 1.600 3.300 1.600", 1.7)),
    "Emoji": (FACE, SMILE),
    "React": (o(11, 13, 9), s("M7.500 15c.9 1.300 2.100 1.900 3.500 1.900s2.600-.6 3.500-1.900", 1.7) + o(8, 10.700, 1.250) + o(14, 10.7, 1.250) + o(19, 5, 5.3), s("M19 1.800v6.400M15.800 5h6.400", 2)),
    "Mic": (MIC, ""), "Headphones": (PHONES, ""),
    "MicOff": (MIC, SLASH_GAP, SLASH), "HeadphonesOff": (PHONES, SLASH_GAP, SLASH),
    "Settings": ("GEAR", o(12, 12, 3.3)),
    "Camera": (r(1.8, 5, 14, 14, 3) + f("M17.300 10.200 21 7.700a.8.8 0 0 1 1.200.7v7.200a.8.8 0 0 1-1.200.7l-3.700-2.500Z"), ""),
    "ScreenShare": (r(2, 3, 20, 14.500, 3) + s("M8 21h8", 2.2), s("M12 13.700V7.300M9.300 9.700 12 7l2.700 2.700", 1.8)),
    "Phone": (PHONE, ""), "Hangup": ('<g transform="rotate(135 12 12)">' + PHONE + "</g>", ""),
    "Send": (f("M3.200 2.300 21.600 10.900a1.200 1.200 0 0 1 0 2.200L3.200 21.700A1.200 1.200 0 0 1 1.600 20.100L4.600 13.200 13 12 4.600 10.800 1.600 3.900A1.200 1.200 0 0 1 3.200 2.300Z"), ""),
    "More": (o(5, 12, 2.1) + o(12, 12, 2.1) + o(19, 12, 2.1), ""),
    "Pin": ('<g transform="rotate(45 12 12)">' + f("M8 1.500h8a1 1 0 0 1 1 1v.8a1 1 0 0 1-.6.900l-.9.4.6 6c2 .9 3.200 2.300 3.200 4a1 1 0 0 1-1 1H5.700a1 1 0 0 1-1-1c0-1.700 1.200-3.100 3.200-4l.6-6-.9-.4A1 1 0 0 1 7 3.300v-.8a1 1 0 0 1 1-1Z") + s("M12 15.500v7", 2) + "</g>", ""),
    "Thread": (f("M5 2.500h14a3 3 0 0 1 3 3v9a3 3 0 0 1-3 3h-6.500L8 21.600a.9.9 0 0 1-1.500-.7V17.500H5a3 3 0 0 1-3-3v-9a3 3 0 0 1 3-3Z"), s("M7 8h10M7 12h6", 1.8)),
    "Unread": (r(2, 4, 20, 16, 3), s("M5.500 8.500 12 13l6.500-4.500", 1.8)),
    "Copy": (r(8, 8, 14, 14, 3) + s("M5 15.500H4.500A1.500 1.500 0 0 1 3 14V4.500A1.500 1.500 0 0 1 4.500 3H14a1.500 1.500 0 0 1 1.500 1.500V5"), ""),
    "Edit": (f("M14 5.500 18.500 10 8.300 20.200a2 2 0 0 1-.9.5L3.200 21.900a.9.900 0 0 1-1.100-1.100L3.300 16.600a2 2 0 0 1 .5-.9ZM15.400 4.100l1.300-1.300a2.300 2.300 0 0 1 3.200 0l1.300 1.300a2.300 2.300 0 0 1 0 3.200L19.900 8.600Z"), ""),
    "Delete": (s("M3.500 5.500h17", 2.2) + f("M9 2h6a1 1 0 0 1 1 1v1.500H8V3a1 1 0 0 1 1-1ZM4.900 8h14.200l-.9 11.700A2.500 2.500 0 0 1 15.700 22H8.300a2.500 2.500 0 0 1-2.500-2.300Z"), s("M10 11.500v6M14 11.500v6", 1.6)),
    "Inbox": (f("M6 3h12a3 3 0 0 1 3 3v12a3 3 0 0 1-3 3H6a3 3 0 0 1-3-3V6a3 3 0 0 1 3-3Z"), f("M5 5h14v8.500h-3.700a1 1 0 0 0-1 .8 2.400 2.400 0 0 1-4.600 0 1 1 0 0 0-1-.8H5Z")),
    "Help": (o(12, 12, 10), s("M9.300 9.300a2.800 2.800 0 1 1 4 2.700c-.9.400-1.300.9-1.300 1.800", 2) + o(12, 17, 1.250)),
    "Members": (SIDE + f("M16 3.300a4.300 4.300 0 0 1 0 8.400 6.300 6.300 0 0 0 0-8.400ZM18.200 13.900c2.300.8 3.800 2.600 3.800 4.900V20a1.800 1.800 0 0 1-1.800 1.800h-1.700c.3-.5.5-1.100.5-1.800v-1.200c0-1.900-.3-3.500-.8-4.900Z"), ""),
    "UserPlus": (SIDE + s("M19.500 7v6M16.500 10h6", 2.1), ""), "UserCheck": (SIDE + s("M16.500 10.200 18.500 12.200 22.200 8", 2.1), ""), "UserX": (SIDE + s("M17.200 7.700l4.600 4.600M21.800 7.700l-4.600 4.600", 2.1), ""),
    "User": (PERSON, ""),
    "Rules": (r(4, 2, 16, 20, 3), s("M8 7.500h8M8 12h8M8 16.500h4.500", 1.8)),
    "Message": (BUBBLE, ""), "Forum": (BUBBLE, DOTS),
    "Warning": (f("M10 3.200a2.300 2.300 0 0 1 4 0l8 14.300a2.300 2.300 0 0 1-2 3.500H4a2.300 2.300 0 0 1-2-3.500Z"), s("M12 8.500v4.500", 2.1) + o(12, 16.800, 1.300)),
    "Info": (o(12, 12, 10), s("M12 11.500v5", 2.1) + o(12, 7.700, 1.300)),
    "Compass": (o(12, 12, 10), f("M16.700 6.600 14.300 13.300a1.700 1.700 0 0 1-1 1L6.600 16.700a.4.400 0 0 1-.5-.5L8.700 10.700a1.700 1.700 0 0 1 1-1L16.200 6.100a.4.400 0 0 1 .5.5Z")),
    "Calendar": (f("M5 4h14a3 3 0 0 1 3 3v12a3 3 0 0 1-3 3H5a3 3 0 0 1-3-3V7a3 3 0 0 1 3-3Z") + s("M7.500 2.200V5M16.500 2.200V5", 2.2), s("M5.500 9.700h13", 1.700) + r(13.500, 13.500, 4, 4, 1)),
    "File": (f("M6 1.800h7V7a2.500 2.500 0 0 0 2.500 2.500H20.500V19.700a2.500 2.500 0 0 1-2.500 2.500H6a2.500 2.500 0 0 1-2.500-2.500V4.300A2.500 2.500 0 0 1 6 1.800ZM14.800 2.200 20 7.700H15.500a.7.7 0 0 1-.7-.7Z"), ""),
    "Clock": (o(12, 12, 10), s("M12 6.500V12l3.500 2", 2)),
    "Spoiler": (f("M12 4.500c5 0 8.700 3.300 10.300 6.700a2 2 0 0 1 0 1.600C20.700 16.200 17 19.500 12 19.500S3.300 16.200 1.700 12.800a2 2 0 0 1 0-1.600C3.300 7.800 7 4.500 12 4.500Z"), o(12, 12, 4), o(12, 12, 2.2)),
    "Image": (r(2, 3, 20, 18, 3), o(8, 8.700, 2) + f("M5 18a.8.8 0 0 1-.6-1.300L7.800 12.800a1 1 0 0 1 1.500 0L11 14.700l3.700-4.500a1 1 0 0 1 1.500 0l3.600 4.500V17.200a.8.8 0 0 1-.8.8Z")),
    "MoreVertical": (o(12, 5, 2.1) + o(12, 12, 2.1) + o(12, 19, 2.1), ""),
    "Bell": (f("M12 2a7 7 0 0 0-7 7v3.600L3.300 15.700A1.500 1.500 0 0 0 4.600 18h14.800a1.500 1.500 0 0 0 1.300-2.300L19 12.600V9a7 7 0 0 0-7-7ZM9 19.500h6a3 3 0 0 1-6 0Z"), ""),
    "Monitor": (r(2, 3, 20, 14, 3) + s("M8 21h8M12 17v4", 2.2), r(4.5, 5.5, 15, 9, 1)),
    "Keyboard": (r(1.5, 5, 21, 14, 3), s("M6 9.500h.01M10 9.500h.01M14 9.500h.01M18 9.500h.01M8 14.500h8", 2)),
    "Gamepad": (r(1.5, 6, 21, 12.5, 6), s("M7.500 9.800v5M5 12.300h5", 1.9) + o(15.2, 13.8, 1.3) + o(18, 10.8, 1.3)),
    "Palette": (f("M12 2a10 10 0 1 0 0 20 2 2 0 0 0 1.600-3.200 2 2 0 0 1 1.600-3.200H18a4 4 0 0 0 4-4C22 6.200 17.500 2 12 2Z"), o(7, 11, 1.5) + o(10, 6.8, 1.5) + o(15, 6.800, 1.5) + o(18, 10.6, 1.5)),
    "Puzzle": (f("M9.500 4.700a2.500 2.500 0 0 1 5 0V6H17a2 2 0 0 1 2 2v2.500h.700a2.500 2.500 0 0 1 0 5H19V19a2 2 0 0 1-2 2h-3v-1a2 2 0 0 0-4 0v1H6a2 2 0 0 1-2-2v-4h1a2 2 0 0 0 0-4H4V8a2 2 0 0 1 2-2h3.500Z"), ""),
    "Shield": (f("M11.200 2.200a2 2 0 0 1 1.600 0l6.500 2.700A1.800 1.800 0 0 1 20.500 6.600V11.500c0 5-3.400 8.700-7.700 10.300a2 2 0 0 1-1.600 0C6.900 20.200 3.500 16.500 3.500 11.500V6.600A1.800 1.800 0 0 1 4.700 4.900Z"), s("M8.500 11.800l2.500 2.500 4.500-4.600", 1.9)),
    "IdCard": (r(1.5, 4, 21, 16, 3), o(8, 10, 2.2) + f("M4.500 16.200c0-1.900 1.500-3.200 3.500-3.200s3.500 1.300 3.500 3.200Z") + s("M14.500 9.500h4.500M14.500 13.500h4.500", 1.7)),
    "Moon": (f("M20.500 14.700A9.500 9.500 0 1 1 9.300 3.500a.8.8 0 0 1 1 1 8 8 0 0 0 9.200 9.200.8.8 0 0 1 1 1Z"), ""),
}
# Lucide outlines, 24-unit paths with a 2-unit stroke.
STROKED = {
    "Hash": "M4 9h16M4 15h16M10 3 8 21M16 3l-2 18", "Plus": "M5 12h14M12 5v14", "Reply": "M20 18v-2a4 4 0 0 0-4-4H4M9 17l-5-5 5-5",
    "Forward": "M4 18v-2a4 4 0 0 1 4-4h12M15 17l5-5-5-5", "Search": "M21 21l-4.340-4.340M11 3a8 8 0 1 0 0 16 8 8 0 1 0 0-16",
    "ChevronDown": "M6 9l6 6 6-6", "ChevronRight": "M9 18l6-6-6-6", "ChevronLeft": "M15 18l-6-6 6-6", "Close": "M18 6 6 18M6 6l12 12",
    "ChevronUp": "M18 15l-6-6-6 6", "LogOut": "M16 17l5-5-5-5M21 12H9M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4",
    "Refresh": "M3 12a9 9 0 0 1 9-9 9.750 9.750 0 0 1 6.740 2.740L21 8M21 3v5h-5M21 12a9 9 0 0 1-9 9 9.750 9.750 0 0 1-6.740-2.740L3 16M8 16H3v5",
    "Globe": "M12 2a10 10 0 1 0 0 20 10 10 0 1 0 0-20M12 2a15 15 0 0 0 0 20 15 15 0 0 0 0-20M2 12h20", "Music": "M9 18V5l12-2v13M6 15a3 3 0 1 0 0 6 3 3 0 1 0 0-6M18 13a3 3 0 1 0 0 6 3 3 0 1 0 0-6",
    "Accessibility": "M12 2.500a1.500 1.500 0 1 0 0 3 1.500 1.500 0 1 0 0-3M4 8l5.500 1.500h5L20 8M9.500 9.500V14L7.500 21.500M14.500 9.500V14l2 7.500M9.500 14h5", "Sliders": "M4 6h8M18 6h2M4 12h2M12 12h8M4 18h9M19 18h1M15 4v4M9 10v4M16 16v4",
    "ArrowLeft": "M12 19l-7-7 7-7M19 12H5", "ArrowRight": "M5 12h14M12 5l7 7-7 7", "ArrowUp": "M5 12l7-7 7 7M12 19V5", "ArrowDown": "M12 5v14M19 12l-7 7-7-7",
    "Check": "M20 6 9 17l-5-5", "List": "M3 5h.01M3 12h.01M3 19h.01M8 5h13M8 12h13M8 19h13", "Format": "M12 4v16M4 7V5a1 1 0 0 1 1-1h14a1 1 0 0 1 1 1v2M9 20h6",
    "Bold": "M6 12h9a4 4 0 0 1 0 8H7a1 1 0 0 1-1-1V5a1 1 0 0 1 1-1h7a4 4 0 0 1 0 8", "Italic": "M19 4h-9M14 20H5M15 4 9 20", "Code": "M16 18l6-6-6-6M8 6l-6 6 6 6",
    "Link": "M10 13a5 5 0 0 0 7.540.540l3-3a5 5 0 0 0-7.070-7.070l-1.720 1.710M14 11a5 5 0 0 0-7.540-.540l-3 3a5 5 0 0 0 7.070 7.070l1.710-1.710",
    "Download": "M12 15V3M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4M7 10l5 5 5-5", "External": "M15 3h6v6M10 14 21 3M18 13v6a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h6",
}


def gear():
    """Eight rounded teeth around a disc."""
    out = [o(12, 12, 7.6)]
    for i in range(8):
        out.append(f'<rect x="9.700" y="1.500" width="4.600" height="7" rx="1.500" fill="#fff" transform="rotate({i * 45} 12 12)"/>')
    return "".join(out)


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
        svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="{SIZE}" height="{SIZE}" viewBox="0 0 24 24">{body}</svg>'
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
    layers = [s(STROKED[name])] if name in STROKED else [gear() if part == "GEAR" else part for part in FILLED[name]]
    contours = []
    for loop in trace(*coverage(layers)):
        points = [(round(x), round(SIZE - y)) for x, y in simplify(loop, 0.35)]
        if len(points) > 2: contours.append(points)
    return contours


def icons():
    names = sorted([*FILLED, *STROKED])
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
    else: sys.exit(__doc__)
