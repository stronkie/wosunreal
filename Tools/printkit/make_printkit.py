#!/usr/bin/env python3
"""Stronkie Soft Unreal Kit - automatic print kit for every game.

Makes, in Docs/PrintKit/:
  <Game>_PC_Manual_A5.pdf      the manual (A5 pages, cover + controls + pages)
  <Game>_PC_Box_Cover_A3.pdf   box cover: back | spine | front
  <Game>_PC_CD_Label.pdf       CD labels (full game + free demo), print at 100 %
  <Game>_PC_CD_Case_Back.pdf   jewel case back inlay
  <Game>_PC_CD_Sleeve.pdf      CD booklet / sleeve (front + inside)
  <Game>_PC_USB_Labels.pdf     labels for a USB stick (full + demo)
  <Game>_PC_PrintKit.zip       all of the above
Reads: Config/DefaultGame.ini (title, version), Tools/printkit/game.json (texts),
       Content/StronkieData/Art/loading_screen.jpg (cover art; or cover.jpg / cover.png if present),
       Docs/screenshots/*.png|jpg (optional; else parts of the cover are used).
Created By Mark Stronks, Stronkie Soft (c) 2026
"""
import configparser, glob, json, os, re, zipfile
from reportlab.lib.pagesizes import A3, A4, A5, landscape
from reportlab.lib.units import mm
from reportlab.lib.colors import HexColor, white
from reportlab.pdfgen import canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.utils import ImageReader
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(ROOT, 'Docs', 'PrintKit'); os.makedirs(OUT, exist_ok=True)
GF = '/usr/share/fonts/truetype/google-fonts/'
for n, f in [('Pop', 'Poppins-Regular'), ('PopB', 'Poppins-Bold'), ('PopM', 'Poppins-Medium')]:
    pdfmetrics.registerFont(TTFont(n, GF + f + '.ttf'))

NIGHT, NIGHT2 = HexColor('#100b22'), HexColor('#241a48')
GOLD, CYAN, LAV, GREY = HexColor('#ffc81a'), HexColor('#59e6ff'), HexColor('#cbb8ff'), HexColor('#9a93b8')
CREDIT = 'Created By Mark Stronks, Stronkie Soft (c) 2026'

ini = configparser.ConfigParser(strict=False, interpolation=None)
ini.optionxform = str
ini.read_string(re.sub(r'^\+', '', open(os.path.join(ROOT, 'Config', 'DefaultGame.ini')).read(), flags=re.M))
kit = ini['/Script/StronkieKit.StronkieKitSettings']
TITLE = kit.get('GameTitle', 'Stronkie Soft Game')
SUB = kit.get('Subtitle', '')
VER = ini['/Script/EngineSettings.GeneralProjectSettings'].get('ProjectVersion', '1.0')
G = json.load(open(os.path.join(HERE, 'game.json')))
FILE = re.sub(r'[^A-Za-z0-9]', '', TITLE.title()) + '_PC'

art_dir = os.path.join(ROOT, 'Content', 'StronkieData', 'Art')
COVER = next((p for p in [os.path.join(art_dir, n) for n in ('cover.jpg', 'cover.png', 'loading_screen.jpg')] if os.path.exists(p)))
cover_img = Image.open(COVER).convert('RGB')
shots = sorted(glob.glob(os.path.join(ROOT, 'Docs', 'screenshots', '*.png')) + glob.glob(os.path.join(ROOT, 'Docs', 'screenshots', '*.jpg')))
TMP = os.path.join(OUT, '_tmp'); os.makedirs(TMP, exist_ok=True)


def crop(img, box, name):
    W, H = img.size
    p = os.path.join(TMP, name + '.jpg')
    img.crop((int(box[0] * W), int(box[1] * H), int(box[2] * W), int(box[3] * H))).save(p, quality=90)
    return p


if not shots:   # no game screenshots yet: use parts of the cover art
    shots = [crop(cover_img, b, f'shot{i}') for i, b in enumerate(
        [(0.03, 0.30, 0.48, 0.92), (0.55, 0.35, 0.98, 0.78), (0.35, 0.40, 0.65, 0.95), (0.62, 0.55, 0.98, 0.92)])]


def fill_image(c, path, x, y, w, h):
    """Draw an image covering the box (cropped to fit, no stretching)."""
    im = Image.open(path)
    iw, ih = im.size
    s = max(w / iw, h / ih)
    dw, dh = iw * s, ih * s
    c.saveState()
    p = c.beginPath(); p.rect(x, y, w, h); c.clipPath(p, stroke=0, fill=0)
    c.drawImage(ImageReader(path), x + (w - dw) / 2, y + (h - dh) / 2, dw, dh)
    c.restoreState()


def bg(c, x, y, w, h, col=NIGHT):
    c.setFillColor(col); c.rect(x, y, w, h, stroke=0, fill=1)


def text(c, s, x, y, size, font='PopB', col=white, anchor='l'):
    c.setFillColor(col); c.setFont(font, size)
    {'l': c.drawString, 'c': c.drawCentredString, 'r': c.drawRightString}[anchor](x, y, s)


def wrap(c, s, x, y, width, size, font='Pop', col=white, lead=1.35):
    c.setFont(font, size); c.setFillColor(col)
    words, line = s.split(), ''
    for w in words:
        t = (line + ' ' + w).strip()
        if pdfmetrics.stringWidth(t, font, size) > width:
            c.drawString(x, y, line); y -= size * lead; line = w
        else:
            line = t
    if line: c.drawString(x, y, line); y -= size * lead
    return y


def bullets(c, items, x, y, width, size, col=white):
    for it in items:
        text(c, '•', x, y, size, 'PopB', GOLD)
        y = wrap(c, it, x + size * 1.1, y, width - size * 1.1, size, 'Pop', col) - size * 0.25
    return y


def logo_block(c, cx, top, width, small=False):
    text(c, 'STRONKIE SOFT PRESENTS', cx, top, width * 0.03 if not small else width * 0.045, 'PopM', LAV, 'c')


def footer(c, x, y, w, size=6.5):
    text(c, CREDIT + '   -   V' + VER, x + w / 2, y, size, 'Pop', GREY, 'c')


# ------------------------------------------------------------------ box A3 (back | spine | front)
def box():
    W, H = landscape(A3)
    c = canvas.Canvas(os.path.join(OUT, FILE + '_Box_Cover_A3.pdf'), pagesize=(W, H))
    spine = 30 * mm
    panel = (W - spine) / 2
    bg(c, 0, 0, W, H)
    # front: the cover art fills it (the art already has the title and logo)
    fill_image(c, COVER, panel + spine, 0, panel, H)
    # (the cover art already carries title, logo and edition)
    # spine
    bg(c, panel, 0, spine, H, NIGHT2)
    c.saveState(); c.translate(panel + spine / 2 + 4 * mm, H / 2); c.rotate(-90)
    text(c, TITLE.upper(), 0, 0, 22, 'PopB', GOLD, 'c'); c.restoreState()
    text(c, 'STRONKIE', panel + spine / 2, 16 * mm, 9, 'PopB', white, 'c')
    text(c, 'SOFT', panel + spine / 2, 11 * mm, 9, 'PopB', white, 'c')
    text(c, 'PC', panel + spine / 2, H - 14 * mm, 12, 'PopB', CYAN, 'c')
    # back
    m = 14 * mm
    y = H - m - 8
    text(c, G['tagline'], m, y, 22, 'PopB', GOLD); y -= 14
    y = wrap(c, G['blurb'], m, y - 10, panel - 2 * m, 11.5, 'Pop', white) - 8
    sw, sh = (panel - 2 * m - 6 * mm) / 2, (panel - 2 * m - 6 * mm) / 2 * 0.56
    for i, s in enumerate(shots[:4]):
        fill_image(c, s, m + (i % 2) * (sw + 6 * mm), y - sh - (i // 2) * (sh + 6 * mm), sw, sh)
    y -= 2 * sh + 6 * mm + 14
    y = bullets(c, G['features'], m, y, panel - 2 * m, 11)
    text(c, 'SYSTEM: ' + G['system'], m, 22 * mm, 7.5, 'Pop', LAV)
    text(c, CREDIT + '  -  V' + VER, m, 17 * mm, 7.5, 'Pop', GREY)
    text(c, 'STRONKIE SOFT', panel - m, 17 * mm, 18, 'PopB', white, 'r')
    text(c, 'stronkie.itch.io', panel - m, 12 * mm, 8, 'Pop', LAV, 'r')
    c.showPage(); c.save()


# ------------------------------------------------------------------ CD labels (117 mm discs, 41 mm hole)
def cd_disc(c, cx, cy, demo):
    r, hole = 58.5 * mm, 20.5 * mm
    c.saveState()
    p = c.beginPath(); p.circle(cx, cy, r); c.clipPath(p, stroke=0, fill=0)
    fill_image(c, COVER, cx - r, cy - r, 2 * r, 2 * r)
    c.setFillColor(HexColor('#000000')); c.setFillAlpha(0.5); c.rect(cx - r, cy - r, 2 * r, r * 0.62, stroke=0, fill=1); c.setFillAlpha(1)
    c.restoreState()
    text(c, TITLE.upper(), cx, cy - 28 * mm, 11, 'PopB', GOLD, 'c')
    text(c, ('FREE DEMO - ' if demo else '') + G['edition'], cx, cy - 33 * mm, 7, 'PopB', CYAN, 'c')
    text(c, 'V' + VER + ' - Windows 10 / 11', cx, cy - 37.5 * mm, 6, 'Pop', white, 'c')
    text(c, CREDIT, cx, cy - 41.5 * mm, 5.5, 'Pop', white, 'c')
    c.setStrokeColor(GREY); c.setDash(2, 2); c.setLineWidth(0.5)
    c.circle(cx, cy, r, stroke=1, fill=0); c.circle(cx, cy, hole, stroke=1, fill=0)
    c.setFillColor(white); c.circle(cx, cy, hole, stroke=0, fill=1); c.setDash()


def cd_label():
    W, H = A4
    c = canvas.Canvas(os.path.join(OUT, FILE + '_CD_Label.pdf'), pagesize=A4)
    text(c, 'CD labels: cut along the outer circle (118 mm) and the inner circle (41 mm). Print at 100 % (no scaling).', W / 2, H - 12 * mm, 7, 'Pop', GREY, 'c')
    cd_disc(c, W / 2, H * 0.71, False)
    cd_disc(c, W / 2, H * 0.29, True)
    c.showPage(); c.save()


# ------------------------------------------------------------------ jewel case back inlay (151 x 118 mm, spines 6.5 mm)
def case_back():
    W, H = A4
    c = canvas.Canvas(os.path.join(OUT, FILE + '_CD_Case_Back.pdf'), pagesize=A4)
    iw, ih, sp = 151 * mm, 118 * mm, 6.5 * mm
    x, y = (W - iw) / 2, H - 30 * mm - ih
    text(c, 'CD jewel case back inlay: 151 x 118 mm, fold the two 6.5 mm spines. Print at 100 %.', W / 2, H - 14 * mm, 7, 'Pop', GREY, 'c')
    bg(c, x, y, iw, ih)
    bg(c, x, y, sp, ih, NIGHT2); bg(c, x + iw - sp, y, sp, ih, NIGHT2)
    for sx, rot in ((x + sp / 2 + 2, 90), (x + iw - sp / 2 - 2, -90)):
        c.saveState(); c.translate(sx, y + ih / 2); c.rotate(rot)
        text(c, TITLE.upper() + '  -  ' + G['edition'], 0, 0, 7, 'PopB', GOLD, 'c'); c.restoreState()
    m = sp + 6 * mm
    yy = y + ih - 9 * mm
    text(c, G['tagline'], x + iw / 2, yy, 13, 'PopB', GOLD, 'c')
    yy = wrap(c, G['blurb'], x + m, yy - 13, iw - 2 * m, 7.2) - 3
    sw = (iw - 2 * m - 9 * mm) / 4; sh = sw * 0.62
    for i, s in enumerate(shots[:4]):
        fill_image(c, s, x + m + i * (sw + 3 * mm), yy - sh, sw, sh)
    yy -= sh + 9
    bullets(c, G['features'][:4], x + m, yy, iw - 2 * m, 6.8)
    text(c, 'SYSTEM: ' + G['system'], x + m, y + 9 * mm, 5.3, 'Pop', LAV)
    text(c, CREDIT + ' - V' + VER, x + m, y + 5 * mm, 5.3, 'Pop', GREY)
    text(c, 'STRONKIE SOFT', x + iw - m, y + 6 * mm, 11, 'PopB', white, 'r')
    c.setStrokeColor(GREY); c.setDash(2, 2); c.rect(x, y, iw, ih); c.line(x + sp, y, x + sp, y + ih); c.line(x + iw - sp, y, x + iw - sp, y + ih)
    c.showPage(); c.save()


# ------------------------------------------------------------------ CD sleeve / booklet (2 x 120 x 120 mm)
def sleeve():
    W, H = 270 * mm, 160 * mm
    c = canvas.Canvas(os.path.join(OUT, FILE + '_CD_Sleeve.pdf'), pagesize=(W, H))
    s = 120 * mm; x, y = 15 * mm, 20 * mm
    text(c, 'CD booklet: 240 x 120 mm, fold in the middle (front on the right). Print at 100 %.', W / 2, H - 10 * mm, 7, 'Pop', GREY, 'c')
    bg(c, x, y, s, s)
    yy = y + s - 10 * mm
    text(c, 'Getting started', x + 8 * mm, yy, 11, 'PopB', CYAN)
    yy = wrap(c, G['manual_pages'][1][1], x + 8 * mm, yy - 13, s - 16 * mm, 7) - 6
    text(c, 'Controls', x + 8 * mm, yy, 11, 'PopB', CYAN); yy -= 12
    for k, v in G['controls']:
        text(c, k, x + 8 * mm, yy, 6.5, 'PopB', GOLD); text(c, v, x + 44 * mm, yy, 6.5, 'Pop', white); yy -= 9
    text(c, CREDIT, x + 8 * mm, y + 6 * mm, 5.5, 'Pop', GREY)
    fill_image(c, COVER, x + s, y, s, s)
    c.setStrokeColor(GREY); c.setDash(2, 2); c.rect(x, y, 2 * s, s); c.line(x + s, y, x + s, y + s)
    c.showPage(); c.save()


# ------------------------------------------------------------------ USB stick labels (60 x 18 mm, 4 x full + 4 x demo)
def usb():
    W, H = A4
    c = canvas.Canvas(os.path.join(OUT, FILE + '_USB_Labels.pdf'), pagesize=A4)
    text(c, 'USB stick labels (60 x 18 mm). Cut along the dashed lines. Print at 100 %.', W / 2, H - 14 * mm, 7, 'Pop', GREY, 'c')
    lw, lh = 60 * mm, 18 * mm
    for i in range(8):
        x = 25 * mm + (i % 2) * (lw + 15 * mm); y = H - 40 * mm - (i // 2) * (lh + 10 * mm)
        bg(c, x, y, lw, lh)
        fill_image(c, COVER, x, y, lh * 1.5, lh)
        text(c, TITLE.upper(), x + lh * 1.5 + 2.5 * mm, y + lh - 6 * mm, 7.5, 'PopB', GOLD)
        text(c, ('FREE DEMO' if i >= 4 else 'FULL GAME') + ' - PC - V' + VER, x + lh * 1.5 + 2.5 * mm, y + lh - 10.5 * mm, 5.5, 'PopB', CYAN)
        text(c, 'Stronkie Soft', x + lh * 1.5 + 2.5 * mm, y + 3 * mm, 5.5, 'Pop', white)
        c.setStrokeColor(GREY); c.setDash(2, 2); c.rect(x, y, lw, lh); c.setDash()
    c.showPage(); c.save()


# ------------------------------------------------------------------ manual A5
def manual():
    W, H = A5
    c = canvas.Canvas(os.path.join(OUT, FILE + '_Manual_A5.pdf'), pagesize=A5)
    c.setTitle(TITLE + ' - Manual'); c.setAuthor('Mark Stronks, Stronkie Soft')
    # cover
    bg(c, 0, 0, W, H)
    fill_image(c, COVER, 0, H * 0.3, W, H * 0.7)
    text(c, 'MANUAL', W / 2, H * 0.22, 30, 'PopB', GOLD, 'c')
    text(c, TITLE.upper(), W / 2, H * 0.16, 14, 'PopB', white, 'c')
    text(c, G['edition'] + '  -  V' + VER, W / 2, H * 0.12, 9, 'PopM', CYAN, 'c')
    footer(c, 0, 12 * mm, W, 7)
    c.showPage()
    page = 2

    def page_head(title):
        bg(c, 0, 0, W, H, HexColor('#fbf8ff'))
        bg(c, 0, H - 22 * mm, W, 22 * mm)
        text(c, title, 14 * mm, H - 14 * mm, 16, 'PopB', GOLD)
        text(c, TITLE, W - 14 * mm, H - 14 * mm, 7, 'Pop', LAV, 'r')

    def page_foot():
        text(c, str(page), W / 2, 9 * mm, 8, 'Pop', GREY, 'c')

    # story + features
    page_head('Welcome'); y = H - 36 * mm
    y = wrap(c, G['blurb'], 14 * mm, y, W - 28 * mm, 10.5, 'Pop', NIGHT) - 8
    y = wrap(c, G['manual_pages'][0][1], 14 * mm, y, W - 28 * mm, 10, 'Pop', NIGHT) - 10
    fill_image(c, shots[0], 14 * mm, y - 55 * mm, W - 28 * mm, 55 * mm); y -= 65 * mm
    bullets(c, G['features'], 14 * mm, y, W - 28 * mm, 9.5, NIGHT)
    page_foot(); c.showPage(); page += 1
    # controls
    page_head('Controls'); y = H - 38 * mm
    for k, v in G['controls']:
        text(c, k, 14 * mm, y, 10, 'PopB', NIGHT2)
        y = wrap(c, v, 62 * mm, y, W - 76 * mm, 9.5, 'Pop', NIGHT) - 7
    y -= 6
    y = wrap(c, 'Joysticks: any classic USB joystick works (Competition Pro USB, Speedlink and others): '
                'move = walk, fire = jump / choose, second fire = use. The camera follows you by itself.', 14 * mm, y, W - 28 * mm, 9, 'Pop', NIGHT)
    page_foot(); c.showPage(); page += 1
    # the other pages, two per page
    rest = G['manual_pages'][1:]
    for i in range(0, len(rest), 2):
        page_head(rest[i][0]); y = H - 36 * mm
        y = wrap(c, rest[i][1], 14 * mm, y, W - 28 * mm, 10.5, 'Pop', NIGHT) - 12
        if i + 1 < len(rest):
            text(c, rest[i + 1][0], 14 * mm, y, 14, 'PopB', NIGHT2); y -= 18
            y = wrap(c, rest[i + 1][1], 14 * mm, y, W - 28 * mm, 10.5, 'Pop', NIGHT) - 12
        if len(shots) > 1 + i // 2:
            fill_image(c, shots[1 + i // 2], 14 * mm, max(20 * mm, y - 60 * mm), W - 28 * mm, min(60 * mm, y - 20 * mm))
        page_foot(); c.showPage(); page += 1
    # credits
    page_head('Credits'); y = H - 40 * mm
    for k, v in [('Game', 'Mark Stronks'), ('Label', 'Stronkie Soft'), ('Engine', 'Unreal Engine (Epic Games)'),
                 ('Music player', 'pocketmod (MIT licence)'), ('Music', 'Stronkie Music Kit')]:
        text(c, k, 14 * mm, y, 10, 'PopB', NIGHT2); text(c, v, 55 * mm, y, 10, 'Pop', NIGHT); y -= 16
    y -= 10
    wrap(c, 'Thank you for supporting Stronkie Soft! More games: stronkie.itch.io', 14 * mm, y, W - 28 * mm, 10, 'PopB', NIGHT)
    footer(c, 0, 14 * mm, W, 7)
    page_foot(); c.showPage()
    c.save()


for f in (box, cd_label, case_back, sleeve, usb, manual):
    f()
for p in glob.glob(os.path.join(TMP, '*')): os.remove(p)
os.rmdir(TMP)
pdfs = sorted(glob.glob(os.path.join(OUT, FILE + '_*.pdf')))
with zipfile.ZipFile(os.path.join(OUT, FILE + '_PrintKit.zip'), 'w', zipfile.ZIP_DEFLATED) as z:
    for p in pdfs: z.write(p, os.path.basename(p))
print('\n'.join(os.path.basename(p) for p in pdfs))
