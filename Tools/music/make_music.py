#!/usr/bin/env python3
"""Music for a Stronkie Soft Unreal game, made with the Stronkie Music Kit (SMK).

Writes real ProTracker .mod files into Content/StronkieData/Music/ (the kit's
MOD player plays them in the game) + MP3 previews in Docs/music_preview/.
Needs the SMK from the amiga-toolkit: set SMK=<amiga-toolkit>/music (default
/home/claude/amiga-toolkit/music).  Every melody here is our own.
Created By Mark Stronks, Stronkie Soft (c) 2026
"""
import os, sys
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.environ.get('SMK', '/home/claude/amiga-toolkit/music'))
from smk import Song, P, M, mix

OUT = os.path.join(ROOT, 'Content', 'StronkieData', 'Music'); os.makedirs(OUT, exist_ok=True)
PRE = os.path.join(ROOT, 'Docs', 'music_preview'); os.makedirs(PRE, exist_ok=True)
PREVIEW = '--nopreview' not in sys.argv

BANK = ['flute', 'strings', 'choir', 'horn', 'brass', 'harp', 'bass', 'pad', 'glock',
        'pizz', 'kick', 'snare', 'hat', 'ohat', 'crash', 'tom', 'timpani']
songs, kinds = {}, {}

# ------------------------------------------------ title: "Many worlds, one hero" (D major)
a = M('D4:4 F#4:4 A4:8 D5:8 C#5:4 B4:4 A4:8 F#4:8 G4:4 A4:4 B4:4 C#5:4 '
      'D5:12 A4:4 B4:4 A4:4 G4:4 F#4:4 E4:8 G4:4 F#4:4 E4:16')
b = M('D4:4 F#4:4 A4:8 D5:8 E5:4 F#5:4 G5:8 F#5:4 E5:4 D5:4 C#5:4 B4:4 C#5:4 '
      'D5:8 A4:8 B4:4 C#5:4 D5:4 E5:4 F#5:8 E5:4 C#5:4 D5:16')
ca = ['D', 'D', 'D', 'G', 'D', 'G', 'A', 'A']
cb = ['D', 'D', 'G', 'G', 'D', 'G', 'A', 'D']
t = Song('Title', BANK, bpm=132, filter=False)
t.add(P(4, chords=['D', 'G', 'D', 'A'], voice='harpbells', vinst='harp', drums='roll', bass='root',
        level=0.38, grow=0.8, fill=True))
t.add(P(8, melody=a, lead='horn', chords=ca, voice='echo', drums='march', bass='root', level=0.55),
      loop_here=True)
t.add(P(8, melody=b, lead='horn', chords=cb, voice='harm', vinst='strings', drums='rock', bass='pump', level=0.85))
t.add(P(8, melody=a, lead='brass', chords=ca, voice='harm', vinst='choir', drums='rock', bass='pump', level=0.95))
t.add(P(8, melody=b, lead='brass', chords=cb, voice='harm', vinst='strings', drums='drive', bass='walk',
        tr=2, level=1.0))
songs['title'] = t; kinds['title'] = 'menu'

# ------------------------------------------------ village: calm waltz (G major, 3/4)
v1 = M('G4:4 B4:4 D5:4 E5:8 D5:4 C5:4 B4:4 A4:4 B4:12 '
       'A4:4 B4:4 C5:4 D5:8 B4:4 A4:4 G4:4 F#4:4 G4:12')
v2 = M('B4:4 D5:4 G5:4 F#5:8 E5:4 E5:4 D5:4 C5:4 D5:12 '
       'C5:4 E5:4 G5:4 F#5:4 E5:4 D5:4 C5:4 A4:4 F#4:4 G4:12')
cv1 = ['G', 'C', 'Am', 'G', 'Am', 'G', 'D', 'G']
cv2 = ['G', 'D', 'C', 'G', 'C', 'D', 'D', 'G']
v = Song('Village', BANK, bpm=108, bar=12, filter=True)
v.add(P(4, chords=['G', 'C', 'D', 'G'], voice='harpbells', vinst='harp', drums='tick3', bass='root',
        level=0.45, grow=0.7))
v.add(P(8, melody=v1, lead='flute', chords=cv1, voice='echo', drums='bwaltz', bass='root', level=0.6),
      loop_here=True)
v.add(P(8, melody=v2, lead='flute', chords=cv2, voice='harm', vinst='strings', drums='waltz', bass='walk', level=0.75))
v.add(P(8, melody=v1, lead='glock', chords=cv1, voice='harm', vinst='pizz', drums='waltz2', bass='walk', level=0.8))
v.add(P(8, melody=v2, lead='horn', chords=cv2, voice='harm', vinst='strings', drums='waltz', bass='walk',
        level=0.85))
songs['village'] = v; kinds['village'] = 'game'

# ------------------------------------------------ garden: moonlit, a little mysterious (E minor)
g1 = M('E4:8 G4:8 B4:16 A4:8 G4:8 F#4:16 E4:8 F#4:8 G4:8 B4:8 A4:32')
g2 = M('B4:8 D5:8 E5:16 D5:8 B4:8 A4:16 G4:8 A4:8 B4:8 G4:8 E4:32')
cg1 = ['Em', 'C', 'D', 'Bm', 'Em', 'G', 'Am', 'B']
cg2 = ['G', 'D', 'C', 'Em', 'C', 'G', 'Am', 'Em']
g = Song('Garden', BANK, bpm=92, filter=True)
g.add(P(4, chords=['Em', 'C', 'Am', 'B'], voice='harpbells', vinst='harp', drums='roll', bass='root',
        level=0.25, grow=0.6))
g.add(P(8, melody=g1, lead='flute', chords=cg1, voice='echo', vinst='harp', drums='march', bass='root', level=0.5),
      loop_here=True)
g.add(P(8, melody=g2, lead='flute', chords=cg2, voice='harm', vinst='pad', drums='march', bass='walk', level=0.6))
g.add(P(8, melody=g1, lead='glock', chords=cg1, voice='harm', vinst='choir', drums='rock', bass='walk', level=0.95))
g.add(P(8, melody=g2, lead='strings', chords=cg2, voice='harm', vinst='pad', drums='march', bass='root', level=0.65))
songs['garden'] = g; kinds['garden'] = 'game'

# ------------------------------------------------ moondance: "Two moons rising, one heart beating,
# dance until the stars go home..."  (D major waltz)
d1 = M('A4:4 F#4:4 A4:4 D5:8 C#5:4 B4:4 A4:4 F#4:4 A4:12 '
       'G4:4 E4:4 G4:4 B4:8 A4:4 G4:4 F#4:4 E4:4 D4:12')
d2 = M('D5:4 E5:4 F#5:4 G5:8 F#5:4 E5:4 D5:4 B4:4 A4:12 '
       'B4:4 C#5:4 D5:4 E5:8 D5:4 C#5:4 B4:4 C#5:4 D5:12')
cd1 = ['D', 'Bm', 'G', 'D', 'Em', 'A', 'A', 'D']
cd2 = ['G', 'A', 'D', 'Bm', 'G', 'A', 'A', 'D']
d = Song('Moon Dance', BANK, bpm=126, bar=12, filter=False)
d.add(P(4, chords=['D', 'G', 'A', 'D'], voice='harpbells', vinst='harp', drums='tick3', bass='root',
        level=0.45, grow=0.8))
d.add(P(8, melody=d1, lead='flute', chords=cd1, voice='harm', vinst='strings', drums='bwaltz', bass='root', level=0.65),
      loop_here=True)
d.add(P(8, melody=d2, lead='choir', chords=cd2, voice='harm', vinst='strings', drums='waltz', bass='walk', level=0.8))
d.add(P(8, melody=d1, lead='horn', chords=cd1, voice='harm', vinst='choir', drums='waltz2', bass='walk', level=0.9))
d.add(P(8, melody=d2, lead='brass', chords=cd2, voice='harm', vinst='strings', drums='waltz', bass='walk',
        tr=2, level=1.0))
songs['moondance'] = d; kinds['moondance'] = 'game'

# ------------------------------------------------ meadow: open, pastoral (F major, 6/8 feel in 12)
m1 = M('C5:6 A4:6 F4:6 A4:6 C5:6 D5:6 C5:12 A4:6 G4:6 F4:6 G4:6 A4:12 G4:12')
m2 = M('F5:6 E5:6 D5:6 C5:6 D5:6 E5:6 F5:12 C5:6 A4:6 B4:6 G4:6 F4:24')
mc1 = ['F', 'F', 'Bb', 'F', 'Dm', 'Bb', 'C', 'C']
mc2 = ['Bb', 'F', 'Gm', 'C', 'F', 'Dm', 'C', 'F']
md = Song('Meadow', BANK, bpm=100, bar=12, filter=True)
md.add(P(4, chords=['F', 'Bb', 'C', 'F'], voice='harpbells', vinst='harp', drums='tick3', bass='root', level=0.2, grow=0.7))
md.add(P(8, melody=m1, lead='flute', chords=mc1, voice='echo', vinst='harp', drums='bwaltz', bass='root', level=0.55), loop_here=True)
md.add(P(8, melody=m2, lead='flute', chords=mc2, voice='harm', vinst='strings', drums='waltz', bass='walk', level=0.7))
md.add(P(8, melody=m1, lead='horn', chords=mc1, voice='harm', vinst='choir', drums='waltz2', bass='walk', level=1.0))
md.add(P(8, melody=m2, lead='glock', chords=mc2, voice='echo', vinst='harp', drums='bwaltz', bass='root', level=0.45))
songs['meadow'] = md; kinds['meadow'] = 'game'

# ------------------------------------------------ indoor: cosy, slow (library, workshop)
i1 = M('D4:8 F#4:8 A4:16 G4:8 F#4:8 E4:16 F#4:8 A4:8 D5:8 C#5:8 B4:32')
i2 = M('B4:8 A4:8 G4:16 F#4:8 E4:8 D4:16 E4:8 F#4:8 G4:8 E4:8 D4:32')
ic1 = ['D', 'G', 'Em', 'A', 'D', 'Bm', 'G', 'A']
ic2 = ['G', 'D', 'Em', 'Bm', 'G', 'A', 'A', 'D']
ind = Song('Indoor', BANK, bpm=84, filter=True)
ind.add(P(4, chords=['D', 'G', 'A', 'D'], voice='harpbells', vinst='harp', drums='roll', bass='root', level=0.25, grow=0.6))
ind.add(P(8, melody=i1, lead='glock', chords=ic1, voice='echo', vinst='harp', drums='march', bass='root', level=0.45), loop_here=True)
ind.add(P(8, melody=i2, lead='flute', chords=ic2, voice='echo', vinst='glock', drums='march', bass='root', level=0.55))
ind.add(P(8, melody=i1, lead='flute', chords=ic1, voice='harm', vinst='harp', drums='rock', bass='root', level=0.85))
ind.add(P(8, melody=i2, lead='glock', chords=ic2, voice='harm', vinst='pizz', drums='march', bass='root', level=0.5))
songs['indoor'] = ind; kinds['indoor'] = 'game'

# ------------------------------------------------ cave: crystal echoes (A minor)
c1 = M('A4:16 E5:8 C5:8 B4:16 G4:16 A4:8 C5:8 E5:8 D5:8 B4:32')
c2 = M('C5:16 B4:8 A4:8 G4:16 E4:16 F4:8 A4:8 C5:8 B4:8 A4:32')
cc1 = ['Am', 'F', 'G', 'Em', 'Am', 'C', 'Dm', 'E']
cc2 = ['F', 'C', 'G', 'Am', 'F', 'Dm', 'E', 'Am']
cv = Song('Crystal Cave', BANK, bpm=76, filter=True)
cv.add(P(4, chords=['Am', 'F', 'Dm', 'E'], voice='harpbells', vinst='glock', drums='roll', bass='root', level=0.2, grow=0.6))
cv.add(P(8, melody=c1, lead='glock', chords=cc1, voice='echo', vinst='pad', drums='march', bass='root', level=0.4), loop_here=True)
cv.add(P(8, melody=c2, lead='choir', chords=cc2, voice='harm', vinst='pad', drums='march', bass='walk', level=0.55))
cv.add(P(8, melody=c1, lead='strings', chords=cc1, voice='harm', vinst='choir', drums='rock', bass='walk', level=0.95))
cv.add(P(8, melody=c2, lead='glock', chords=cc2, voice='echo', vinst='pad', drums='march', bass='root', level=0.45))
songs['cave'] = cv; kinds['cave'] = 'game'

# ------------------------------------------------ gorge: adventure (E minor, driving)
g1 = M('E4:4 G4:4 B4:8 E5:8 D5:4 B4:4 A4:8 G4:8 A4:4 B4:4 C5:8 B4:4 A4:4 G4:4 F#4:4 E4:16 G4:8 A4:8 B4:16')
g2 = M('B4:4 D5:4 E5:8 G5:8 F#5:4 E5:4 D5:8 B4:8 C5:4 D5:4 E5:8 D5:4 C5:4 B4:4 A4:4 B4:16 D5:8 C5:8 B4:16')
gc1 = ['Em', 'Em', 'C', 'D', 'Am', 'C', 'B', 'Em']
gc2 = ['G', 'D', 'C', 'Em', 'C', 'Am', 'B', 'B']
gg = Song('Gorge', BANK, bpm=138, filter=False)
gg.add(P(4, chords=['Em', 'C', 'D', 'B'], voice='harpbells', vinst='pizz', drums='roll', bass='root', level=0.35, grow=0.8))
gg.add(P(8, melody=g1, lead='horn', chords=gc1, voice='echo', vinst='strings', drums='march', bass='root', level=0.6), loop_here=True)
gg.add(P(8, melody=g2, lead='brass', chords=gc2, voice='harm', vinst='strings', drums='rock', bass='pump', level=0.8))
gg.add(P(8, melody=g1, lead='strings', chords=gc1, voice='harm', vinst='choir', drums='drive', bass='walk', level=1.0))
gg.add(P(8, melody=g2, lead='horn', chords=gc2, voice='harm', vinst='pizz', drums='march', bass='root', level=0.65))
songs['gorge'] = gg; kinds['gorge'] = 'game'

# ------------------------------------------------ mountain: wide, cold, brave (D minor, Crystal Mountains)
mo1 = M('D4:8 A4:8 D5:16 C5:8 A4:8 F4:16 G4:8 A4:8 C5:8 A4:8 D4:32')
mo2 = M('F4:8 A4:8 C5:16 D5:8 E5:8 F5:16 E5:8 D5:8 C5:8 A4:8 D5:32')
moc1 = ['Dm', 'Dm', 'Bb', 'F', 'C', 'Gm', 'A', 'Dm']
moc2 = ['F', 'C', 'Dm', 'Bb', 'Gm', 'C', 'A', 'Dm']
mo = Song('Crystal Mountains', BANK, bpm=96, filter=True)
mo.add(P(4, chords=['Dm', 'Bb', 'C', 'A'], voice='harpbells', vinst='pad', drums='roll', bass='root', level=0.2, grow=0.7))
mo.add(P(8, melody=mo1, lead='flute', chords=moc1, voice='echo', vinst='pad', drums='march', bass='root', level=0.45), loop_here=True)
mo.add(P(8, melody=mo2, lead='horn', chords=moc2, voice='harm', vinst='strings', drums='march', bass='walk', level=0.65))
mo.add(P(8, melody=mo1, lead='brass', chords=moc1, voice='harm', vinst='choir', drums='rock', bass='walk', level=1.0))
mo.add(P(8, melody=mo2, lead='glock', chords=moc2, voice='echo', vinst='pad', drums='march', bass='root', level=0.5))
songs['mountain'] = mo; kinds['mountain'] = 'game'

# ------------------------------------------------ temple: mysterious, sacred (E minor -> G)
t1 = M('E4:16 B4:16 A4:8 G4:8 F#4:16 G4:16 A4:8 B4:8 E4:32')
t2 = M('G4:16 D5:16 C5:8 B4:8 A4:16 B4:16 C5:8 A4:8 B4:32')
tc1 = ['Em', 'Em', 'C', 'D', 'Em', 'Am', 'B', 'Em']
tc2 = ['G', 'D', 'C', 'Am', 'Em', 'C', 'D', 'B']
tp = Song('Sky Temple', BANK, bpm=72, filter=True)
tp.add(P(4, chords=['Em', 'C', 'Am', 'B'], voice='harpbells', vinst='choir', drums='roll', bass='root', level=0.2, grow=0.6))
tp.add(P(8, melody=t1, lead='choir', chords=tc1, voice='echo', vinst='pad', drums='march', bass='root', level=0.45), loop_here=True)
tp.add(P(8, melody=t2, lead='glock', chords=tc2, voice='harm', vinst='choir', drums='march', bass='walk', level=0.6))
tp.add(P(8, melody=t1, lead='strings', chords=tc1, voice='harm', vinst='choir', drums='rock', bass='walk', level=0.95))
tp.add(P(8, melody=t2, lead='harp', chords=tc2, voice='echo', vinst='pad', drums='march', bass='root', level=0.45))
songs['temple'] = tp; kinds['temple'] = 'game'

report = []
for k, s0 in songs.items():
    s = s0.build()
    rep, st, rate = mix.automix(s, kinds[k])
    report.append(mix.report_line(f'{k} ({s.name})', rep))
    data, _ = s.module()
    open(os.path.join(OUT, f'{k}.mod'), 'wb').write(data)
    if PREVIEW:
        mix.preview(st, rate, os.path.join(PRE, f'{k}.mp3'), measured=rep['lufs'])
print('\n'.join(report))
