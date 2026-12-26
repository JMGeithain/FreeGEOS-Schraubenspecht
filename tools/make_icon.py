#!/usr/bin/env python3
"""Programmsymbol von Schraubenspecht: der Specht zieht eine Schraube aus dem
Brett. Benutzt die Zeichenfunktionen aus make_sprites.py.

Erzeugt Specht/sricon.goh (64x40, 48x30, 32x20, 15x15 - 4 Bit mit Maske),
icon/specht-64x40.pcx zum Nachbearbeiten im Icon-Editor und icon/vorschau.png.
Aufruf: python3 tools/make_icon.py
Copyright 2026 Johannes Moeller, Syhra - Apache License 2.0"""
from pathlib import Path
from PIL import Image
import numpy as np
import make_sprites as m
from zeichnen import C, EGA

E = [tuple(v/255 for v in c) for c in EGA]
BLACK, RED, LRED, BROWN, LGREY, DGREY, YEL, WHITE, GREEN, LGREEN = (E[i] for i in (0, 4, 12, 6, 7, 8, 14, 15, 2, 10))

def head(g, x, y, s):
    """Kopf von der Seite, Schnabel nach links"""
    p = lambda *q: [(x+a*s, y+b*s) for a, b in q]
    g.poly(p((-.75,-.25),(-2.3,.12),(-.75,.42)), LGREY, BLACK, 1)
    g.ell(x, y, s, s*.97, BLACK, BLACK, .5)
    g.blob(p((-.8,.1),(-.3,-.45),(.45,-.25),(.65,.4),(0,.72)), WHITE, None)
    g.blob(p((-.7,-.65),(-.15,-1.15),(.7,-1.15),(1.3,-.8),(.95,-.4),(.2,-.6)), LRED, BLACK, .9)
    g.ell(x-.2*s, y+.02*s, .26*s, .3*s, BLACK, None)
def screw(g, x, y, r):
    g.ell(x, y, r, r, LGREY, BLACK, 1); g.ell(x-.4, y-.4, r*.7, r*.7, WHITE, None)
    g.poly([(x-r*.5,y),(x+r*.5,y)], None, BLACK, 1.3, False); g.poly([(x,y-r*.5),(x,y+r*.5)], None, BLACK, 1.3, False)
def icon(w, h):
    if w == 15: g = C(15, 15, 0, 0, 8); head(g, 9, 8.6, 5)
    else:
        g = C(64, 40, 0, 0, h/5)
        g.poly([(2,2),(31,2),(31,38),(2,38)], YEL, BLACK, 1.1)               # Brett
        g.poly([(2,35),(31,35),(31,38),(2,38)], BROWN, None)
        g.poly([(6,6),(13,6),(13,33),(6,33)], LGREEN, BLACK, 1)              # Holz
        screw(g, 9.5, 10.5, 4); screw(g, 9.5, 28.5, 4)
        g.ell(22, 28, 3, 3, BLACK, None)
        g.blob([(46,20),(57,23),(61,33),(58,42),(42,42),(40,30)], WHITE, BLACK, 1.1)
        g.blob([(53,21),(61,26),(63,36),(60,43),(53,42),(51,30)], BLACK, None)
        for y in (29, 34): g.poly([(54,y),(60,y-1)], None, WHITE, 1.6, False)
        head(g, 47, 15.5, 10); screw(g, 22, 16.5, 4.6)
    rgb, al = g.rgba(); d = ((rgb[..., None, :]-np.array(EGA, float)[None, None])**2).sum(3)
    return np.where(al >= .5, d.argmin(2), -1)

def raw(p):
    """unkomprimiertes 4-Bit-Bitmap mit Maske, je Zeile Maske und Punkte"""
    out = []; h, w = p.shape
    for r in p:
        out += [int(''.join('1' if v >= 0 else '0' for v in r[x:x+8]).ljust(8, '0'), 2) for x in range(0, w, 8)]
        v = [max(int(q), 0) for q in r]+[0]*(w & 1); out += [v[i] << 4 | v[i+1] for i in range(0, len(v), 2)]
    return out

root = Path(__file__).resolve().parent.parent
out = ['/* Erzeugt von tools/make_icon.py - Schraubenspecht-Symbol */\n\n']; pics = []
for name, size, style, w, h in (('SRLargeIconMoniker', 'large', 'icon', 64, 40), ('SRSmallIconMoniker', 'standard', 'icon', 48, 30),
                                ('SRTinyIconMoniker', 'tiny', 'icon', 32, 20), ('SRMiniIconMoniker', 'tiny', 'tool', 15, 15)):
    p = icon(w, h); assert p.shape == (h, w), p.shape; pics.append(p); d = raw(p)
    out.append('@visMoniker %s = {\n    size = %s;\n    style = %s;\n    aspectRatio = normal;\n    color = color4;\n'
               '    cachedSize = %d, %d;\n    gstring {\n\tGSDrawBitmapAtCP(%d),\n\tBitmap(%d, %d, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
               '%s,\n\tGSEndString()\n    }\n}\n\n' % (name, size, style, w, h, len(d)+6, w, h,
               ',\n'.join('\t\t'+', '.join('0x%02x' % v for v in d[i:i+16]) for i in range(0, len(d), 16))))
(root/'Specht/sricon.goh').write_text(''.join(out), newline='\n')
im = Image.fromarray(np.where(pics[0] < 0, 15, pics[0]).astype(np.uint8), 'P'); im.putpalette(sum(map(list, EGA), [])+[0]*720)
im.save(root/'icon/specht-64x40.pcx')
sheet = Image.new('RGB', (840, 176), (170, 170, 170)); x = 8
for p in pics:
    a = np.array(EGA, np.uint8)[np.maximum(p, 0)]; a[p < 0] = 170
    i = Image.fromarray(a).resize((p.shape[1]*4, p.shape[0]*4), 0); sheet.paste(i, (x, 8)); x += i.width+20
sheet.crop((0, 0, x, 176)).save(root/'icon/vorschau.png')
