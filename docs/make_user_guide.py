#!/usr/bin/env python3
"""Builds docs/Keystone User Guide.pdf  (pip install reportlab pillow)

Same layout as the other Humble Bexar Audio guides: cover, contents, installing on
macOS / Windows / iOS, quick start, the panel, every control, finishes, starting
settings, troubleshooting, uninstalling and specifications.
Screenshots come from docs/images (made by tools/snapshot.cpp).
"""
import os
from PIL import Image as PILImage, ImageDraw, ImageFont
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER, TA_LEFT
from reportlab.lib.pagesizes import letter
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import inch
from reportlab.platypus import (BaseDocTemplate, Frame, Image, KeepTogether, NextPageTemplate, PageBreak,
                                PageTemplate, Paragraph, Spacer, Table, TableStyle)
from reportlab.platypus.tableofcontents import TableOfContents

HERE = os.path.dirname(os.path.abspath(__file__))
IMG = os.path.join(HERE, "images")

# Humble Bexar bear head icon, centred at the top of the cover page (Humble-Bexar-Logo-Options.md)
BEAR_ICON = os.path.join(os.path.dirname(HERE), "Resources", "logo", "humble-bexar-bear-head-icon.png")
OUT = os.path.join(HERE, "Keystone User Guide.pdf")
VERSION = "1.1.0"

INK = colors.HexColor("#1b1d21")
AMBER = colors.HexColor("#c8781a")
STEEL = colors.HexColor("#3d4959")
LIGHT = colors.HexColor("#f2f0ec")
RULE = colors.HexColor("#d5d1c8")

# ---------------------------------------------------------------- styles
body = ParagraphStyle("body", fontName="Helvetica", fontSize=10, leading=14.2, textColor=INK, spaceAfter=6)
small = ParagraphStyle("small", parent=body, fontSize=8.6, leading=11.5, textColor=colors.HexColor("#555555"))
cell = ParagraphStyle("cell", parent=body, fontSize=8.8, leading=11.6, spaceAfter=0)
cellb = ParagraphStyle("cellb", parent=cell, fontName="Helvetica-Bold")
h1 = ParagraphStyle("h1", fontName="Helvetica-Bold", fontSize=20, leading=24, textColor=STEEL, spaceBefore=4, spaceAfter=10)
h2 = ParagraphStyle("h2", fontName="Helvetica-Bold", fontSize=13, leading=17, textColor=AMBER, spaceBefore=10, spaceAfter=5)
bullet = ParagraphStyle("bullet", parent=body, leftIndent=14, bulletIndent=3, spaceAfter=3)
step = ParagraphStyle("step", parent=body, leftIndent=18, bulletIndent=2, spaceAfter=4)
note = ParagraphStyle("note", parent=body, fontSize=9.4, leading=13, backColor=LIGHT, borderColor=RULE, borderWidth=0.6,
                      borderPadding=(6, 8, 6, 8), spaceBefore=6, spaceAfter=10)
caption = ParagraphStyle("caption", parent=small, alignment=TA_CENTER, spaceBefore=3, spaceAfter=10)
tocs = [ParagraphStyle("toc1", fontName="Helvetica-Bold", fontSize=11, leading=16, textColor=INK, leftIndent=6),
        ParagraphStyle("toc2", fontName="Helvetica", fontSize=9, leading=11.5, textColor=INK, leftIndent=24)]


class Doc(BaseDocTemplate):
    def __init__(self, path):
        super().__init__(path, pagesize=letter, leftMargin=0.8 * inch, rightMargin=0.8 * inch,
                         topMargin=0.85 * inch, bottomMargin=0.8 * inch,
                         title="Keystone User Guide", author="Humble Bexar Audio",
                         subject="Keystone mastering suite - user guide")
        frame = Frame(self.leftMargin, self.bottomMargin, self.width, self.height, id="f")
        self.addPageTemplates([PageTemplate("cover", [frame], onPage=self.cover),
                               PageTemplate("page", [frame], onPage=self.decorate)])

    def afterFlowable(self, f):
        if isinstance(f, Paragraph) and f.style.name in ("h1", "h2"):
            level = 0 if f.style.name == "h1" else 1
            text = f.getPlainText()
            key = "k%d" % id(f)
            self.canv.bookmarkPage(key)
            self.canv.addOutlineEntry(text, key, level=level)
            self.notify("TOCEntry", (level, text, self.page, key))

    def decorate(self, c, d):
        w, h = letter
        c.saveState()
        c.setFillColor(STEEL); c.rect(0, h - 0.42 * inch, w, 0.42 * inch, stroke=0, fill=1)
        c.setFillColor(AMBER); c.rect(0, h - 0.46 * inch, w, 0.04 * inch, stroke=0, fill=1)
        c.setFillColor(colors.white); c.setFont("Helvetica-Bold", 9)
        c.drawString(0.8 * inch, h - 0.27 * inch, "KEYSTONE  MASTERING SUITE")
        c.drawRightString(w - 0.8 * inch, h - 0.27 * inch, "HUMBLE BEXAR AUDIO")
        c.setFillColor(colors.HexColor("#777777")); c.setFont("Helvetica", 8)
        c.drawString(0.8 * inch, 0.45 * inch, "Keystone User Guide  |  version %s" % VERSION)
        c.drawRightString(w - 0.8 * inch, 0.45 * inch, "Page %d" % d.page)
        c.restoreState()

    def cover(self, c, d):
        w, h = letter
        c.saveState()
        c.setFillColor(colors.HexColor("#202429")); c.rect(0, 0, w, h, stroke=0, fill=1)
        icon = 1.2 * inch
        c.drawImage(BEAR_ICON, (w - icon) / 2, h - 0.45 * inch - icon, icon, icon, mask="auto")
        c.setFillColor(AMBER); c.rect(0, h * 0.58, w, 0.06 * inch, stroke=0, fill=1)
        c.setFillColor(colors.white)
        c.setFont("Helvetica-Bold", 46); c.drawString(0.8 * inch, h * 0.66, "KEYSTONE")
        c.setFont("Helvetica", 16); c.drawString(0.82 * inch, h * 0.66 - 28, "Mastering Suite")
        c.setFont("Helvetica-Bold", 22); c.setFillColor(AMBER); c.drawString(0.82 * inch, h * 0.66 + 62, "USER GUIDE")
        c.setFillColor(colors.HexColor("#c9c9c9")); c.setFont("Helvetica", 10.5)
        c.drawString(0.82 * inch, h * 0.66 - 52, "Era, Genre & Style profiles  |  7-band EQ  |  Stereo spread  |  Loudness & true-peak limiting")
        shot = os.path.join(IMG, "silver.png")
        if os.path.exists(shot):
            iw = w - 1.6 * inch
            c.drawImage(shot, 0.8 * inch, h * 0.12, width=iw, height=iw * 900 / 1400, mask="auto")
        c.setFillColor(colors.white); c.setFont("Helvetica-Bold", 13)
        c.drawString(0.8 * inch, 0.6 * inch, "HUMBLE BEXAR AUDIO")
        c.setFont("Helvetica", 9); c.setFillColor(colors.HexColor("#b5b5b5"))
        c.drawRightString(w - 0.8 * inch, 0.6 * inch, "Version %s  |  AU, VST3, AUv3  |  macOS, Windows, iOS" % VERSION)
        c.restoreState()


def P(t, s=body):
    return Paragraph(t, s)


def bullets(items, style=bullet):
    return [Paragraph(t, style, bulletText="\u2022") for t in items]


def steps(items):
    return [Paragraph(t, step, bulletText="%d." % (i + 1)) for i, t in enumerate(items)]


def table(rows, widths, header=True, zebra=True):
    data = [[Paragraph(str(c), cellb if (header and r == 0) or (ci == 0) else cell) for ci, c in enumerate(row)]
            for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    st = [("VALIGN", (0, 0), (-1, -1), "TOP"),
          ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE),
          ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
          ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5)]
    if header:
        st += [("BACKGROUND", (0, 0), (-1, 0), STEEL), ("TEXTCOLOR", (0, 0), (-1, 0), colors.white)]
        data[0] = [Paragraph(str(c), ParagraphStyle("hdr", parent=cellb, textColor=colors.white)) for c in rows[0]]
        t = Table(data, colWidths=widths, repeatRows=1)
    if zebra:
        for r in range(1 if header else 0, len(rows)):
            if r % 2 == 0:
                st.append(("BACKGROUND", (0, r), (-1, r), LIGHT))
    t.setStyle(TableStyle(st))
    return t


def picture(name, width, cap=None):
    path = os.path.join(IMG, name)
    with PILImage.open(path) as im:
        w, h = im.size
    out = [Image(path, width=width, height=width * h / w)]
    if cap:
        out.append(P(cap, caption))
    return KeepTogether(out)


def crop(name, box, out_name):
    """Crop a region of a screenshot (base 1400 x 900 coordinates) into docs/images."""
    with PILImage.open(os.path.join(IMG, name)) as im:
        sx = im.size[0] / 1400.0
        im.crop(tuple(int(v * sx) for v in box)).save(os.path.join(IMG, out_name))
    return out_name


CALLOUTS = [  # number, x, y (base coordinates), label
    (1, 40, 104, "Profile: Era, Genre, Style"), (2, 1086, 100, "Profile Amount"),
    (3, 1340, 112, "Active profile screen"), (4, 60, 300, "EQ curve screen"),
    (5, 74, 446, "Band GAIN, FREQ and Q knobs"), (6, 850, 262, "EQ ON"),
    (7, 950, 300, "Vectorscope"), (8, 1340, 300, "Spread and Side/Mid readouts"),
    (9, 1340, 404, "Phase correlation and LEDs"), (10, 1000, 540, "SPREAD and MONO BASS"),
    (11, 1340, 540, "Output meters"), (12, 60, 672, "TARGET, GAIN, CEILING"),
    (13, 420, 684, "MATCH and RESET METER"), (14, 560, 672, "Loudness screen"),
    (15, 1120, 676, "Limiter and glue meters"), (16, 40, 850, "FINISH swatches (8 circles)"),
    (17, 1248, 852, "BYPASS"), (18, 1232, 56, "? INSTRUCTIONS"),
]


def annotated():
    src = os.path.join(IMG, "silver.png")
    out = os.path.join(IMG, "annotated.png")
    im = PILImage.open(src).convert("RGB")
    sx = im.size[0] / 1400.0
    d = ImageDraw.Draw(im)
    try:
        f = ImageFont.truetype("DejaVuSans-Bold.ttf", int(15 * sx))
    except OSError:
        try:
            f = ImageFont.truetype("Arial Bold.ttf", int(15 * sx))
        except OSError:
            f = ImageFont.load_default()
    r = 13 * sx
    for n, x, y, _ in CALLOUTS:
        cx, cy = x * sx, y * sx
        d.ellipse((cx - r - 2, cy - r - 2, cx + r + 2, cy + r + 2), fill=(255, 255, 255))
        d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(200, 120, 26))
        t = str(n)
        bb = d.textbbox((0, 0), t, font=f)
        d.text((cx - (bb[2] - bb[0]) / 2 - bb[0], cy - (bb[3] - bb[1]) / 2 - bb[1]), t, fill=(255, 255, 255), font=f)
    im.save(out)
    return "annotated.png"


# ---------------------------------------------------------------- content
def build():
    doc = Doc(OUT)
    W = doc.width
    s = [NextPageTemplate("page"), PageBreak()]

    toc = TableOfContents(levelStyles=tocs, dotsMinLevel=0)
    s += [P("Contents", h1), toc, PageBreak()]

    # 1 ---------------------------------------------------------------
    s += [P("1. Welcome to Keystone", h1),
          P("Keystone is a mastering plug-in for the last slot on your master bus. Instead of starting from a blank "
            "page, you tell it what you're mastering: the <b>Era</b> you want it to sound like, the <b>Genre</b> and "
            "the <b>Style</b>. Keystone turns those three choices into a gentle tone curve, bus glue, analog-style "
            "colour, a stereo width and a suggested loudness target. From there you fine-tune with a seven-band "
            "equalizer, a stereo spread section with a vectorscope and phase LEDs, and a loudness section that "
            "hits your target with a true-peak limiter."),
          P("The signal flows through Keystone in this order:", body),
          table([["Stage", "What it does"],
                 ["Profile tone", "Broad, gentle EQ moves from the Era + Genre + Style you chose, scaled by Amount."],
                 ["Equalizer", "Your seven bands (Low, Low Mids, Mids, High Mids, Presence, Brightness, Air), on top of the profile."],
                 ["Glue", "Slow, gentle bus compression (up to 2:1). Its threshold follows the music, so it works the same on quiet and loud mixes."],
                 ["Colour", "Era saturation: clean (Modern), tube (Vintage), tape (70s) or console (90s)."],
                 ["Stereo spread", "Mid/side width from mono to twice as wide, with Mono Bass to keep the lows centred."],
                 ["Loudness", "GAIN drives a true-peak lookahead limiter that never lets a peak past CEILING."]],
                [1.3 * inch, W - 1.3 * inch]),
          Spacer(1, 6),
          P("<b>What's in the box:</b> Audio Unit and VST3 plug-ins plus a standalone app for macOS, a VST3 plug-in "
            "and standalone app for Windows, and an AUv3 plug-in with its host app for iPhone and iPad.", body),
          P("System requirements", h2),
          table([["Platform", "Requirement", "Formats"],
                 ["macOS", "10.13 High Sierra or later (Mojave, Catalina, Big Sur, Monterey, Ventura, Sonoma, Sequoia, Tahoe). Apple Silicon and Intel (universal).", "AU, VST3, standalone"],
                 ["Windows", "Windows 10 or 11, 64-bit.", "VST3, standalone"],
                 ["iPhone / iPad", "iOS / iPadOS 12 or later.", "AUv3 (GarageBand, Logic Pro for iPad, AUM, Cubasis...)"]],
                [1.1 * inch, 3.0 * inch, W - 4.1 * inch]),
          P("Keystone works on stereo and mono tracks at any sample rate from 22.05 to 192 kHz. It adds about "
            "1.75 ms of latency (84 samples at 48 kHz), which every modern DAW compensates for automatically.", small),
          PageBreak()]

    # 2 ---------------------------------------------------------------
    s += [P("2. Installing", h1),
          P("macOS", h2),
          *steps(["Quit your DAW.",
                  "Double-click <b>Keystone-%s-macOS.pkg</b> and follow the steps. To choose what gets installed, "
                  "click <b>Customize</b> on the Installation Type page." % VERSION,
                  "If macOS says the installer can't be opened because it's from an unidentified developer, "
                  "Control-click the file and choose <b>Open</b>. Or click <b>Open Anyway</b> in <b>System Settings > "
                  "Privacy &amp; Security</b> (macOS 13 Ventura and later) or <b>System Preferences > Security &amp; "
                  "Privacy > General</b> (macOS 10.13 to 12). Signed and notarized installers open without this warning.",
                  "Open your DAW. In Logic Pro, Keystone is under <b>Audio FX > Audio Units > Humble Bexar Audio > "
                  "Keystone</b>. In Ableton Live, Cubase, Reaper, Studio One, FL Studio or Bitwig, look under "
                  "Humble Bexar Audio in the plug-in browser."]),
          table([["Installed item", "Location"],
                 ["Audio Unit", "/Library/Audio/Plug-Ins/Components/Keystone.component"],
                 ["VST3", "/Library/Audio/Plug-Ins/VST3/Keystone.vst3"],
                 ["Standalone app and this guide", "/Applications/Humble Bexar Audio/"]],
                [2.0 * inch, W - 2.0 * inch]),
          P("Windows", h2),
          *steps(["Close your DAW.",
                  "Run <b>Keystone-%s-Windows-Setup.exe</b>. If Windows SmartScreen appears, click <b>More info > "
                  "Run anyway</b>." % VERSION,
                  "Choose the components (the VST3 is always installed) and finish.",
                  "Open your DAW and rescan plug-ins if it doesn't find Keystone on its own. Keystone is listed under "
                  "Humble Bexar Audio."]),
          table([["Installed item", "Location"],
                 ["VST3", "C:\\Program Files\\Common Files\\VST3\\Keystone.vst3"],
                 ["Standalone app and this guide", "C:\\Program Files\\Humble Bexar Audio\\Keystone\\"],
                 ["Shortcuts", "Start menu > Humble Bexar Audio > Keystone"]],
                [2.0 * inch, W - 2.0 * inch]),
          P("iPhone and iPad", h2),
          P("On iOS, apps reach other people only through TestFlight or the App Store. If you received a TestFlight "
            "invitation, install the TestFlight app, accept the invitation and tap <b>Install</b>. If you're building it "
            "yourself, see the README: open the Xcode project, choose your team for the <b>Keystone_Standalone</b> and "
            "<b>Keystone_AUv3</b> targets, and run it on your device."),
          *steps(["Open the Keystone app once after installing. This registers the plug-in with iOS.",
                  "In GarageBand, Logic Pro for iPad, AUM, Cubasis or any AUv3 host, add an effect on the master or "
                  "stereo output: <b>Audio Units > Humble Bexar Audio > Keystone</b>. It opens in landscape; resize it "
                  "where the host allows."]),
          PageBreak()]

    # 3 ---------------------------------------------------------------
    s += [P("3. Quick start", h1),
          P("Put Keystone last on your master bus, after any other processing, and play the loudest section of the song."),
          *steps(["<b>Choose a profile.</b> Click an ERA, a GENRE and a STYLE. Each click also sets TARGET (and "
                  "MONO BASS) to a suggestion for that combination.",
                  "<b>Set the amount.</b> AMOUNT at 100 % gives the profile as designed. Turn it down for a subtler "
                  "touch, up to 150 % for more.",
                  "<b>Press MATCH</b> and let the loudest part of the song play for 10 to 20 seconds. The light "
                  "blinks while Keystone listens and the GAIN knob moves to reach TARGET. Press <b>STOP</b> (the same "
                  "button) when it settles. It also stops by itself after 30 seconds of music.",
                  "<b>Fine-tune the tone</b> with the seven EQ bands. Drag the numbered dots on the EQ screen or use "
                  "the knobs under it.",
                  "<b>Set the width</b> with SPREAD while you watch the vectorscope and the PHASE LEDs. Keep the "
                  "GOOD LED lit most of the time.",
                  "<b>Compare</b> with BYPASS. The latency doesn't change, so you hear a true before-and-after. "
                  "Note that the processed version is usually louder, so judge tone, not level."]),
          P("<b>Mastering for streaming?</b> Spotify, YouTube, Tidal and Amazon Music are commonly cited as playing "
            "music back at about -14 LUFS, and Apple Music at about -16 LUFS. Louder masters are simply turned down. "
            "For streaming-only releases, set TARGET to -14 LUFS and CEILING to -1.0 dBTP. Use the louder genre "
            "suggestions when you want a competitive level for CD, downloads or DJ use.", note),
          PageBreak()]

    # 4 ---------------------------------------------------------------
    s += [P("4. The faceplate", h1),
          picture(annotated(), W * 0.62, "The Keystone faceplate (Silver finish). Numbers refer to the list below."),
          table([["#", "Item", "#", "Item"]] + [
              [str(CALLOUTS[i][0]), CALLOUTS[i][3], str(CALLOUTS[i + 9][0]), CALLOUTS[i + 9][3]] for i in range(9)],
              [0.3 * inch, W / 2 - 0.3 * inch, 0.3 * inch, W / 2 - 0.3 * inch], zebra=True),
          Spacer(1, 6),
          P("Working with the controls", h2),
          *bullets(["<b>Brand label:</b> the Humble Bexar bear head and HUMBLE BEXAR AUDIO sit at the top right. "
                    "The bear follows the finish (see chapter 9).",
                    "<b>Knobs:</b> drag up or down. Double-click resets to the default. Click the amber number under "
                    "a knob to type a value (for frequencies you can type <i>2.5k</i>).",
                    "<b>EQ screen:</b> drag a numbered dot to change that band's frequency and gain. Scroll over a "
                    "dot to change its Q. Double-click a dot to reset its gain.",
                    "<b>Resizing:</b> drag the bottom-right corner. The panel keeps its proportions from half to "
                    "double size (1400 x 900 at 100 %).",
                    "<b>? INSTRUCTIONS</b> opens a short built-in guide. Click anywhere to close it.",
                    "Every knob and button is automatable, and your settings are saved with the session."]),
          PageBreak()]

    # 5 ---------------------------------------------------------------
    s += [P("5. Profile: Era, Genre and Style", h1),
          picture(crop("silver.png", (30, 80, 1370, 240), "profile.png"), W),
          P("Each of the three rows adds its own small moves. They add up, and AMOUNT scales the whole result. "
            "The profile changes tone (a broad curve, at most 6 dB at any band at 100 %), glue, colour and width; "
            "your own EQ settings stay on top of it. The ACTIVE PROFILE screen shows the result, and on the EQ "
            "screen the dashed blue line is the profile's curve while the amber line is the total."),
          P("Era", h2),
          table([["Era", "Tone", "Colour", "Width", "Feel"],
                 ["Modern", "A touch of low end and air", "Clean, barely there", "Slightly wider", "Open, polished, loud-ready"],
                 ["Vintage", "Warmer low mids, rolled-off top", "Tube: mostly 2nd harmonic", "Narrower", "Round, dense, 60s-style"],
                 ["70s", "Fuller lows and low mids, softer top", "Tape: mostly 3rd harmonic", "Slightly narrower", "Warm, relaxed, analog"],
                 ["90s", "Big lows, scooped mids, crisp presence", "Console: firm, punchy", "As is", "Tight, bright, aggressive"]],
                [0.75 * inch, 1.75 * inch, 1.5 * inch, 1.0 * inch, W - 5.0 * inch]),
          P("Genre", h2),
          table([["Genre", "Tone emphasis", "Suggested TARGET*", "Mono Bass"],
                 ["Rock", "Low end and upper mids for guitars and snare", "-9.5 LUFS", "100 Hz"],
                 ["Grunge", "Heavy lows and low mids, darker top, more colour", "-9.0 LUFS", "100 Hz"],
                 ["Country", "Clean low mids, vocal presence and sparkle", "-11.0 LUFS", "80 Hz"],
                 ["Pop", "Low end, vocal presence, bright and airy", "-9.0 LUFS", "100 Hz"],
                 ["Classical", "Almost flat, a little air, very light glue", "-18.0 LUFS", "off"],
                 ["R&amp;B", "Deep lows, softer mids, smooth highs", "-10.0 LUFS", "120 Hz"],
                 ["Jazz", "Warm low mids, natural top, light glue", "-16.0 LUFS", "off"]],
                [0.9 * inch, 3.0 * inch, 1.3 * inch, W - 5.2 * inch]),
          P("* The Era and Style shift the suggestion: Vintage -3 LU, 70s -2 LU, Modern and 90s +0.5 LU, Cinematic "
            "-2 LU, Punch +0.5 LU, Loud +2 LU. Suggestions stay between -24 and -6 LUFS.", small),
          P("Style", h2),
          table([["Style", "What it adds"],
                 ["Universal", "Nothing extra: Era and Genre only. A safe starting point."],
                 ["Clear", "Less mud (low mids down), more presence and air, a little less colour."],
                 ["Punch", "More low end and attack: the glue uses a slower attack so transients get through."],
                 ["Warm", "Fuller lows and low mids, softer highs, more colour."],
                 ["Cinematic", "Big low end, open top, 25 % wider, 2 LU quieter target for more dynamics."],
                 ["Wide", "35 % wider image, a touch of air, Mono Bass at 120 Hz to keep the lows solid."],
                 ["Loud", "More glue and colour and a target 2 LU louder."]],
                [1.0 * inch, W - 1.0 * inch]),
          P("AMOUNT", h2),
          P("0 % turns the profile off completely (tone, glue, colour and width), leaving only your EQ, stereo and "
            "loudness settings. 100 % is the profile as designed. Up to 150 % exaggerates it."),
          P("Choosing a profile button sets TARGET and MONO BASS to that profile's suggestions. Changing AMOUNT "
            "doesn't. You can always change TARGET and MONO BASS afterwards.", note),
          PageBreak()]

    # 6 ---------------------------------------------------------------
    s += [P("6. Equalizer", h1),
          picture(crop("silver.png", (30, 246, 912, 626), "eq.png"), W),
          P("Seven bands, each with <b>GAIN</b> (big knob), <b>FREQ</b> and <b>Q</b>. They act on top of the profile. "
            "All bands start at 0 dB, so the EQ does nothing until you move a gain."),
          table([["Band", "Shape", "Frequency range", "Default", "Typical use"],
                 ["1 Low", "Low shelf", "20 - 400 Hz", "80 Hz", "Weight and body of kick and bass"],
                 ["2 Low Mids", "Bell", "80 Hz - 1 kHz", "250 Hz", "Mud and boxiness (often a small cut)"],
                 ["3 Mids", "Bell", "250 Hz - 3 kHz", "800 Hz", "Honk, horn-like tone, vocal body"],
                 ["4 High Mids", "Bell", "800 Hz - 6 kHz", "2.5 kHz", "Guitar bite, snare crack, harshness"],
                 ["5 Presence", "Bell", "2 - 10 kHz", "5 kHz", "Vocal clarity and articulation"],
                 ["6 Brightness", "Bell", "4 - 16 kHz", "9 kHz", "Cymbals, sparkle, sibilance"],
                 ["7 Air", "High shelf", "6 - 22 kHz", "15 kHz", "Openness and sheen"]],
                [0.95 * inch, 0.8 * inch, 1.25 * inch, 0.7 * inch, W - 3.7 * inch]),
          Spacer(1, 4),
          table([["Control", "Range", "What it does"],
                 ["GAIN", "-12 to +12 dB", "Boost or cut at the band's frequency."],
                 ["FREQ", "See table", "Centre frequency (bells) or corner frequency (shelves)."],
                 ["Q", "0.20 - 4.00", "Bandwidth. Low Q is broad and musical, high Q is narrow and surgical. On the "
                                     "shelves, Q above about 1 adds a small bump and dip around the corner, like a classic program EQ."],
                 ["EQ ON", "on / off", "Turns your seven bands on (red LED) or off, with a smooth fade. The profile stays on."]],
                [0.8 * inch, 1.1 * inch, W - 1.9 * inch]),
          P("Mastering moves are usually small: 0.5 to 2 dB with a low Q will do more for a whole mix than big, "
            "narrow boosts. If you find yourself cutting or boosting more than 3 to 4 dB, the problem is often "
            "better fixed in the mix.", note),
          PageBreak()]

    # 7 ---------------------------------------------------------------
    s += [P("7. Stereo spread", h1),
          picture(crop("silver.png", (924, 246, 1372, 626), "stereo.png"), W * 0.5),
          table([["Control / display", "Range", "What it does"],
                 ["SPREAD (knob)", "0 - 200 %", "Stereo width. 100 % leaves the image as it is, 0 % is mono, 200 % doubles "
                                                "the side signal. The profile's width multiplies this setting."],
                 ["MONO BASS (knob)", "OFF, 20 - 300 Hz", "Removes the side signal below this frequency, so bass and kick "
                                                         "stay centred and solid (important for vinyl and club systems)."],
                 ["STEREO SPREAD (readout)", "dB and %", "The effective width (your SPREAD times the profile's width) as a "
                                                        "side-signal gain in dB, with the percentage beside it. 0.0 dB = unchanged, "
                                                        "+6.0 dB = 200 %, MONO = 0 %."],
                 ["SIDE / MID (readout)", "dB", "The measured level of the side signal relative to the mid signal at the "
                                               "output. Typical mixes sit between -15 and -6 dB. Near 0 dB, the mix is very wide "
                                               "and may not translate to mono."],
                 ["Vectorscope", "", "Shows the output as a goniometer. A vertical line is mono, a cloud leaning on the L or R "
                                     "diagonal is lopsided, and a horizontal shape means the channels are out of phase."],
                 ["PHASE CORRELATION", "-1 to +1", "How alike the left and right channels are, averaged over 0.3 s."]],
                [1.55 * inch, 1.15 * inch, W - 2.7 * inch]),
          P("Phase LEDs", h2),
          table([["LED", "Correlation", "Meaning"],
                 ["GOOD (green)", "+0.5 to +1", "Healthy stereo. The mix will sound fine in mono."],
                 ["MODERATE (amber)", "0 to +0.5", "Wide. Fine for short moments and wide effects; check the mono sum if it stays here."],
                 ["OUT OF PHASE (red)", "below 0", "The channels are cancelling. In mono, parts of the mix will drop out. "
                                                   "Reduce SPREAD, raise MONO BASS, or check the mix for a polarity problem."]],
                [1.4 * inch, 1.0 * inch, W - 2.4 * inch]),
          P("When there's no signal, all three LEDs are off.", small),
          PageBreak()]

    # 8 ---------------------------------------------------------------
    s += [P("8. Loudness", h1),
          picture(crop("silver.png", (30, 632, 1372, 836), "loudness.png"), W),
          table([["Control / display", "Range", "What it does"],
                 ["TARGET", "-24 to -6 LUFS", "The integrated loudness you want. Choosing a profile sets a suggestion; MATCH aims for it."],
                 ["GAIN", "-12 to +24 dB", "How hard the signal is driven into the limiter. This is what actually sets the loudness. "
                                           "MATCH sets it for you, or turn it yourself."],
                 ["CEILING", "-6.0 to 0.0 dBTP", "The highest true peak (including peaks between samples) the limiter lets through. "
                                                "-1.0 dBTP is a safe value for streaming and lossy formats."],
                 ["MATCH / STOP", "button", "Press, play the loudest section of the song, press again. The green LED blinks while it "
                                            "listens. It ignores silence and quiet passages, and stops by itself after 30 s of music."],
                 ["RESET METER", "button", "Restarts the integrated loudness measurement (and the true-peak hold)."],
                 ["MOMENTARY / SHORT-TERM", "LUFS", "Loudness over the last 0.4 s and 3 s (EBU R128 / ITU-R BS.1770)."],
                 ["INTEGRATED", "LUFS", "Gated loudness since the last reset: the number streaming services and broadcasters use."],
                 ["TRUE PEAK", "dBTP", "Highest true peak since the last reset. Turns red if it goes above CEILING."],
                 ["Loudness bar", "-36 to 0 LUFS", "Short-term loudness (bar), momentary (white line) and TARGET (amber marker)."],
                 ["LIMITER GAIN REDUCTION", "0 - 12 dB", "How much the limiter is turning peaks down. 1 to 4 dB is typical; more "
                                                          "than 6 dB usually starts to flatten the punch."],
                 ["GLUE GAIN REDUCTION", "0 - 6 dB", "How much the profile's glue compressor is working. 0.5 to 2 dB is typical."]],
                [1.55 * inch, 1.1 * inch, W - 2.65 * inch]),
          P("Getting a good MATCH", h2),
          *bullets(["Play the loudest representative section: usually the last chorus. MATCH averages what it hears, so "
                    "if you play a quiet verse too, the loud parts end up a little above TARGET.",
                    "Set the profile and EQ first. Changing them afterwards changes the loudness, so press MATCH again.",
                    "If the limiter is already reducing more than 8 dB, MATCH stops pushing: the target is too loud for this "
                    "mix. Lower TARGET or use the Loud style for more glue before the limiter.",
                    "Check INTEGRATED over the whole song afterwards. Press RESET METER, play the song from the start, "
                    "and nudge GAIN if needed."]),
          PageBreak()]

    # 9 ---------------------------------------------------------------
    s += [P("9. Faceplate finishes", h1),
          P("Choose a finish with the small round <b>FINISH</b> swatches at the <b>bottom left of the faceplate</b>. "
            "The selected swatch has an amber ring and its name appears beside the swatches. Right-clicking the "
            "faceplate or clicking the KEYSTONE logo gives the same choices. Six finishes are brushed metal; the two "
            "<b>Polished Enamel</b> finishes are smooth, glossy paint with no brushed grain. Every finish has "
            "<b>Humble Bexar Audio</b> at the top right. The finish only changes the look. It's saved with your "
            "session, and the last finish you pick becomes the default for new instances."),
          table([["Finish", "Surface", "Look", "Lettering"],
                 ["Silver (default)", "Brushed metal", "Brushed aluminium", "Black"],
                 ["Gunmetal Blue", "Brushed metal", "Dark blued steel", "White"],
                 ["Burnt Orange", "Brushed metal", "Brushed burnt-orange metal", "White"],
                 ["Vintage", "Brushed metal", "Aged champagne brass with darker worn edges and a light patina", "Dark brown"],
                 ["Glacier Blue", "Brushed metal", "Light ice-blue brushed metal with cream enamel knob caps", "Near-black"],
                 ["Pecan", "Brushed metal", "Warm grey-brown brushed metal with a soft wood-like grain", "Near-black"],
                 ["Polished Enamel Cream", "Gloss enamel", "Smooth cream paint with a clear-coat shine", "Dark brown"],
                 ["Polished Enamel Black", "Gloss enamel", "Deep black paint with a clear-coat shine", "Cream"]],
                [1.55 * inch, 1.05 * inch, 3.0 * inch, W - 5.6 * inch]),
          Spacer(1, 8),
          picture(crop("enamel-black.png", (20, 836, 520, 892), "swatches.png"), W * 0.62,
                  "The FINISH swatches at the bottom left (Polished Enamel Black selected)."),
          P("The default finish is stored in <i>~/Library/Application Support/Humble Bexar Audio/Keystone.settings</i> "
            "on macOS and <i>%APPDATA%\\Humble Bexar Audio\\Keystone.settings</i> on Windows.", small),
          PageBreak()]
    half = (W - 10) / 2
    names = [("silver", "Silver"), ("gunmetal-blue", "Gunmetal Blue"), ("burnt-orange", "Burnt Orange"),
             ("vintage", "Vintage"), ("glacier-blue", "Glacier Blue"), ("pecan", "Pecan"),
             ("enamel-cream", "Polished Enamel Cream"), ("enamel-black", "Polished Enamel Black")]
    rows = []
    for i in range(0, len(names), 2):
        iw = half * 0.86
        rows.append([Image(os.path.join(IMG, names[i + k][0] + ".png"), width=iw, height=iw * 900 / 1400) for k in range(2)])
        rows.append([P(names[i + k][1], caption) for k in range(2)])
    grid = Table(rows, colWidths=[half + 5, half + 5])
    grid.setStyle(TableStyle([("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 0),
                              ("TOPPADDING", (0, 0), (-1, -1), 1), ("BOTTOMPADDING", (0, 0), (-1, -1), 1),
                              ("ALIGN", (0, 0), (-1, -1), "CENTER")]))
    s += [P("The eight finishes", h2), grid, PageBreak()]

    # the brand label: bear head + HUMBLE BEXAR AUDIO, by finish
    label_rows = [["Finish", "Bear head", "How the label looks"]]
    bear_for = {"gunmetal-blue": "Cream outline", "enamel-black": "Cream outline"}
    for key, name in names:
        label_rows.append([name, bear_for.get(key, "Black-filled, cream outline"),
                           Image(os.path.join(IMG, "label-%s.png" % key), width=3.4 * inch, height=3.4 * inch * 68 / 720)])
    lt = Table([[Paragraph(str(c), cellb if r == 0 or ci == 0 else cell) if not isinstance(c, Image) else c
                 for ci, c in enumerate(row)] for r, row in enumerate(label_rows)],
               colWidths=[1.55 * inch, 1.45 * inch, W - 3.0 * inch], repeatRows=1)
    lt.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, 0), STEEL),
                            ("TEXTCOLOR", (0, 0), (-1, 0), colors.white),
                            ("VALIGN", (0, 0), (-1, -1), "MIDDLE"),
                            ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE),
                            ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4)]))
    lt._cellvalues[0] = [Paragraph(t, ParagraphStyle("hdrl", parent=cellb, textColor=colors.white)) for t in label_rows[0]]
    s += [P("The Humble Bexar Audio label", h2),
          P("The <b>HUMBLE BEXAR AUDIO</b> label at the top right of every finish starts with the Humble Bexar bear "
            "head. The bear changes with the finish: on the two dark finishes, Gunmetal Blue and Polished Enamel "
            "Black, it is drawn as a cream outline so it stands out; on the other six it is the black-filled bear "
            "with cream linework. The logo is part of the plug-in, so it looks the same in every DAW and on every "
            "computer, and it switches the moment you pick another finish."),
          lt,
          PageBreak()]

    # 10 --------------------------------------------------------------
    s += [P("10. Starting settings", h1),
          P("These are starting points, not rules. Set them, press MATCH, then listen and adjust."),
          table([["Goal", "Profile", "EQ and stereo", "Loudness"],
                 ["Streaming pop single", "Modern / Pop / Clear, 100 %", "Presence +1 dB; Air +1 dB at 15 kHz; Spread 105 %, Mono Bass 100 Hz", "Target -14, Ceiling -1.0"],
                 ["Club-ready pop", "Modern / Pop / Punch, 100 %", "Low +1 dB at 60 Hz, Q 0.7; Mono Bass 120 Hz", "Target -8 to -9, Ceiling -1.0"],
                 ["Classic rock", "70s / Rock / Warm, 100 %", "Low Mids -1 dB at 300 Hz; High Mids +1 dB at 2.5 kHz", "Target -10, Ceiling -1.0"],
                 ["Grunge wall of sound", "90s / Grunge / Loud, 110 %", "Low Mids -1.5 dB at 400 Hz, Q 1.2; Spread 110 %", "Target -8.5, Ceiling -1.0"],
                 ["Country ballad", "Modern / Country / Clear, 80 %", "Presence +1.5 dB at 4 kHz, Q 0.7; Spread 100 %", "Target -12, Ceiling -1.0"],
                 ["R&amp;B slow jam", "Modern / R&amp;B / Warm, 100 %", "Low +1 dB at 50 Hz; Brightness -0.5 dB", "Target -10, Ceiling -1.0"],
                 ["Jazz trio", "Vintage / Jazz / Universal, 70 %", "Air +1 dB; Spread 100 %, Mono Bass off", "Target -16, Ceiling -1.0"],
                 ["Orchestral / film", "Modern / Classical / Cinematic, 100 %", "No EQ to start; Spread 110 %", "Target -18 to -20, Ceiling -1.0"]],
                [1.25 * inch, 1.6 * inch, 2.35 * inch, W - 5.2 * inch]),
          P("Good habits", h2),
          *bullets(["Leave 3 to 6 dB of headroom on the mix bus before Keystone. It doesn't need a loud input.",
                    "Compare with BYPASS at matched level: lower your monitor volume while Keystone is on, so louder "
                    "doesn't fool you into thinking it's better.",
                    "Listen in mono now and then. If the PHASE LEDs show MODERATE or OUT OF PHASE often, reduce SPREAD.",
                    "Keep LIMITER GAIN REDUCTION mostly under 4 dB. If you need more to hit TARGET, lower TARGET."]),
          PageBreak()]

    # 11 --------------------------------------------------------------
    s += [P("11. Troubleshooting", h1),
          table([["Problem", "What to do"],
                 ["Keystone doesn't appear in my DAW",
                  "Rescan plug-ins. In Logic Pro: Logic Pro > Settings (Preferences in older versions) > Plug-in Manager, "
                  "select Keystone and click Reset &amp; Rescan Selection. Check that the plug-in is in the folder listed in chapter 2."],
                 ["macOS says the installer or plug-in can't be opened",
                  "The installer isn't signed. Control-click it and choose Open, or click Open Anyway in System Settings > "
                  "Privacy &amp; Security (macOS 13 and later) or System Preferences > Security &amp; Privacy > General (10.13 to 12)."],
                 ["The installer says it can't be installed on this computer",
                  "Keystone needs macOS 10.13 High Sierra or later. Check your version in Apple menu > About This Mac."],
                 ["Windows SmartScreen blocks the installer", "Click More info > Run anyway."],
                 ["It gets quieter, or doesn't get louder, after MATCH",
                  "MATCH was probably run on a quiet section or stopped too soon. Press MATCH again on the loudest part "
                  "and let it play for at least 10 seconds."],
                 ["MATCH doesn't move GAIN", "Make sure audio is playing through Keystone. MATCH ignores silence and "
                                             "passages more than 8 dB quieter than the loudest part it has heard."],
                 ["The master sounds squashed or flat",
                  "Lower TARGET (or GAIN) until LIMITER GAIN REDUCTION stays mostly under 4 dB. Try the Punch style, or lower AMOUNT."],
                 ["TRUE PEAK turns red", "A peak went above CEILING, usually from a big jump in GAIN. Press RESET METER and play again; "
                                         "if it stays red, lower GAIN slightly."],
                 ["OUT OF PHASE lights up", "Reduce SPREAD, raise MONO BASS, and check the mix for a channel with its polarity flipped."],
                 ["Clicks when switching profiles", "There shouldn't be any: every change is smoothed. If you hear one, "
                                                    "please let us know your DAW, sample rate and buffer size."],
                 ["The window is too big or too small", "Drag the bottom-right corner. It scales from 50 % to 200 %."],
                 ["Automation or settings are missing in an old session",
                  "Keep the same Keystone version in the session. Settings are tied to the plug-in's ID, which never changes "
                  "between versions."]],
                [2.0 * inch, W - 2.0 * inch]),
          PageBreak()]

    # 12 --------------------------------------------------------------
    s += [P("12. Uninstalling", h1),
          P("macOS", h2),
          *bullets(["Delete <i>/Library/Audio/Plug-Ins/Components/Keystone.component</i>",
                    "Delete <i>/Library/Audio/Plug-Ins/VST3/Keystone.vst3</i>",
                    "Delete <i>Keystone.app</i> and <i>Keystone User Guide.pdf</i> from <i>/Applications/Humble Bexar Audio</i>",
                    "Optional: delete <i>~/Library/Application Support/Humble Bexar Audio/Keystone.settings</i> (your default finish)."]),
          P("Windows", h2),
          *bullets(["Open <b>Settings > Apps</b>, find <b>Keystone</b> and click <b>Uninstall</b>, or use <b>Start > "
                    "Humble Bexar Audio > Keystone > Uninstall Keystone</b>. This removes the VST3, the app, the guide "
                    "and the shortcuts.",
                    "Optional: delete <i>%APPDATA%\\Humble Bexar Audio\\Keystone.settings</i>."]),
          P("iPhone and iPad", h2),
          P("Touch and hold the Keystone app icon and choose <b>Remove App > Delete App</b>. The AUv3 plug-in is removed with it."),
          PageBreak(),
          P("13. Specifications", h1),
          table([["Item", "Value"],
                 ["Formats", "AU, VST3, standalone (macOS); VST3, standalone (Windows); AUv3 (iOS / iPadOS)"],
                 ["Systems", "macOS 10.13 High Sierra or later (universal), Windows 10/11 64-bit, iOS / iPadOS 12 or later"],
                 ["Channels", "Stereo or mono"],
                 ["Sample rates", "22.05 to 192 kHz"],
                 ["Latency", "1.5 ms lookahead + 12 samples (84 samples at 48 kHz), reported to the host"],
                 ["Equalizer", "7 bands: 2 shelves and 5 bells, +/-12 dB, Q 0.2 to 4, 64-bit filters, smoothed changes"],
                 ["Glue", "Up to 2:1, 10 dB soft knee, program-adaptive threshold, at most 6 dB of reduction"],
                 ["Colour", "Clean, tube (2nd harmonic), tape (3rd harmonic), console, level compensated"],
                 ["Stereo", "Mid/side width 0 to 200 % (times the profile's width), mono bass 20 to 300 Hz (24 dB/oct)"],
                 ["Limiter", "True-peak lookahead, 8x oversampled detection, 100 ms release, ceiling -6 to 0 dBTP"],
                 ["Loudness meter", "ITU-R BS.1770-4 / EBU R128: momentary, short-term, gated integrated, true peak"],
                 ["Bypass", "Smooth, latency-matched; also follows the host's bypass"],
                 ["Faceplate", "1400 x 900 at 100 %, resizable 50 to 200 %; 8 finishes: Silver, Gunmetal Blue, Burnt Orange, Vintage, Glacier Blue, Pecan (brushed metal); Polished Enamel Cream and Black (gloss)"],
                 ["Manufacturer / plug-in codes", "Hmbx / Kyst"]],
                [1.8 * inch, W - 1.8 * inch]),
          Spacer(1, 14),
          P("Keystone is an independent design by Humble Bexar Audio. Product names mentioned in this guide are "
            "trademarks of their owners and are used only to describe compatibility.", small)]

    doc.multiBuild(s)
    print("wrote", OUT)


if __name__ == "__main__":
    build()
