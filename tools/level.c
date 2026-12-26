/* level.c - denkt sich Bretter fuer Schraubenspecht aus und loest sie.
 *
 * Benutzt Specht/srphysik.goh, also genau die Physik des Spiels. Ein Brett
 * kommt nur ins Spiel, wenn der Loeser es von Anfang bis Ende geschafft hat;
 * seine Loesung wird mitgespeichert und ist im Spiel der Tipp.
 *
 *   gcc -O3 -march=native -w tools/level.c -o /tmp/level -lm
 *   /tmp/level > Specht/srlevel.goh        48 Bretter ausdenken (Minuten)
 *
 * Die fertigen Bretter nachspielen: tools/pruefe_level.sh
 * Physik geaendert? Bretter neu loesen: tools/loese_neu.sh
 *
 * Copyright 2026 Johannes Moeller, Syhra - Apache License 2.0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef __WATCOMC__
typedef unsigned char byte; typedef unsigned int word; typedef int sword;
typedef unsigned long dword; typedef long sdword; typedef int Boolean;
#define chunk
#else
#include <stdint.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <time.h>
typedef uint8_t byte; typedef uint16_t word; typedef int16_t sword;
typedef uint32_t dword; typedef int32_t sdword; typedef int16_t Boolean;
#endif
#define TRUE 1
#define FALSE 0
#include "../Specht/srphysik.goh"
#define NUM_LEVELS 48

/* bis zur Ruhe weiterrechnen; Rueckgabe Schritte, 0 = kam nicht zur Ruhe */
static int settle(void)
{
    int n;
    for (n = 1; n < 700; n++) if (!PhysStep()) return n;
    return 0;
}

#ifndef __WATCOMC__
/* ------------------------------------------------------------ Loeser */
#define MAXN 60000
typedef struct { World w; int parent; byte a, b, depth, open; int f; } Node;
typedef struct { Node *n; int cnt; int *hash; } Pool;

static uint64_t key(const World *w)
{
    uint64_t h = 1469598103934665603ULL; int i;
#define MIX(v) h = (h ^ (uint64_t)(v)) * 1099511628211ULL
    for (i = 0; i < w->nHole; i++) MIX(w->has[i]);
    for (i = 0; i < w->nPlank; i++) {
        const Plank *p = &w->pl[i];
        if (!p->on) { MIX(77777); continue; }
        MIX((p->x + 8192) >> 14); MIX((p->y + 8192) >> 14); MIX(((p->ang + (1 << 15)) & 0xffffff) >> 16);
    }
    return h;
}

#define HSZ 262144
static int sWeight = 2;         /* groesser: kuerzere Loesung, laengere Suche */
/* Rueckgabe Laenge der Loesung (sol = Paare), 0 = keine gefunden */
static int solve(Pool *P, const World *start, int maxExp, byte *sol, int *expanded)
{
    int i, a, b, e, best;
    static uint64_t *keys;
    if (!keys) keys = malloc(MAXN * 8);
    memset(P->hash, 0xff, HSZ * sizeof(int));
    P->cnt = 1; P->n[0].w = *start; P->n[0].parent = -1; P->n[0].depth = 0; P->n[0].open = 1; P->n[0].f = 0;
    keys[0] = key(start); P->hash[keys[0] % HSZ] = 0;
    /* Eimer nach f */
    for (e = 0; e < maxExp; e++) {
        best = -1;
        for (i = 0; i < P->cnt; i++) if (P->n[i].open && (best < 0 || P->n[i].f < P->n[best].f)) best = i;
        if (best < 0) break;
        P->n[best].open = 0;
        for (b = 0; b < start->nHole; b++) {
            wd = P->n[best].w;
            if (Blocker(b) != NO_HOLE) continue;
            for (a = 0; a < start->nHole; a++) {
                uint64_t k; int h; Node *c;
                wd = P->n[best].w;
                if (!wd.has[a]) continue;
                MoveScrew(a, b);
                if (!settle()) continue;
                k = key(&wd);
                for (h = k % HSZ; P->hash[h] >= 0 && keys[P->hash[h]] != k; h = (h + 1) % HSZ) ;
                if (P->hash[h] >= 0) continue;
                if (P->cnt >= MAXN) { *expanded = e; return 0; }
                P->hash[h] = P->cnt; keys[P->cnt] = k;
                c = &P->n[P->cnt++];
                c->w = wd; c->parent = best; c->a = a; c->b = b; c->depth = P->n[best].depth + 1; c->open = 1;
                c->f = c->depth * sWeight + PlanksLeft() * 3;
                { int q; for (q = 0; q < wd.nPlank; q++) if (wd.pl[q].on && wd.pl[q].nPin > 1) c->f += wd.pl[q].nPin; }
                if (!PlanksLeft()) {
                    int n = c->depth, m = n, x = P->cnt - 1;
                    while (P->n[x].parent >= 0) { m--; sol[2*m] = P->n[x].a; sol[2*m+1] = P->n[x].b; x = P->n[x].parent; }
                    *expanded = e + 1;
                    return n;
                }
            }
        }
    }
    *expanded = e;
    return 0;
}

/* Wie oft gewinnt jemand, der ziellos schraubt? in Prozent */
static int luck(const World *start, int len)
{
    int t, m, win = 0, n, i, j; byte A[32*32][2];
    static unsigned r = 12345;
    for (t = 0; t < 60; t++) {
        wd = *start;
        for (m = 0; m < len * 2; m++) {
            n = 0;
            for (j = 0; j < wd.nHole; j++) if (Blocker(j) == NO_HOLE)
                for (i = 0; i < wd.nHole; i++) if (wd.has[i]) { A[n][0] = i; A[n++][1] = j; }
            if (!n) break;
            i = rand_r(&r) % n; MoveScrew(A[i][0], A[i][1]);
            if (!settle()) break;
            if (!PlanksLeft()) { win++; break; }
        }
    }
    return win * 100 / 60;
}

/* ------------------------------------------------------- Bretter ausdenken */
typedef struct { double x, y; } P2;
typedef struct { int color, ri, ns; P2 a[3], b[3]; double r[3]; } GPl;
typedef struct { GPl p[MAX_PLANKS]; int n; } Design;

static double segd(P2 a, P2 b, P2 q)
{
    double dx = b.x-a.x, dy = b.y-a.y, L = dx*dx+dy*dy, t = L ? ((q.x-a.x)*dx+(q.y-a.y)*dy)/L : 0;
    if (t < 0) t = 0; if (t > 1) t = 1;
    return hypot(q.x-a.x-t*dx, q.y-a.y-t*dy);
}
/* Abstand eines Punktes von der Holzflaeche (negativ = darin) */
static double pdist(const GPl *g, P2 q)
{
    double m = 1e9; int k;
    for (k = 0; k < g->ns; k++) {
        double d = segd(g->a[k], g->b[k], q), e = d - g->r[k];
        if (g->ri && g->ri - d > e) e = g->ri - d;
        if (e < m) m = e;
    }
    return m;
}
static P2 gp(double c, double r) { P2 p; p.x = 30+40*c; p.y = 40+40*r; return p; }
static P2 mir(P2 p) { p.x = 300-p.x; return p; }
static int rnd(unsigned *s, int n) { return rand_r(s) % n; }
static int ongrid(P2 q) { double c = (q.x-30)/40, r = (q.y-40)/40; return fabs(c-rint(c)) < .01 && fabs(r-rint(r)) < .01 && c > -.1 && c < 6.1 && r > -.1 && r < 7.1; }

static void bar(GPl *g, P2 a, P2 b) { g->a[g->ns] = a; g->b[g->ns] = b; g->r[g->ns++] = 13; }

/* ein zufaelliges Holz; self = soll zur Mittelachse symmetrisch sein */
static int shape(GPl *g, unsigned *s, int tier, int self)
{
    int t = rnd(s, 100), c, r, L; memset(g, 0, sizeof *g);
    r = rnd(s, 8);
    if (self) {
        if (t < 42) { L = 1 + rnd(s, 3); bar(g, gp(3-L, r), gp(3+L, r)); return 1; }
        if (t < 60) { L = 2 + rnd(s, 4); if (r+L > 7) return 0; bar(g, gp(3, r), gp(3, r+L)); return 1; }
        if (tier < 2) return 0;
        if (t < 74) { double h = rnd(s, 2) ? 1 : 1.5; if (r < 2 || r > 5) return 0; bar(g, gp(3-h, r), gp(3+h, r)); bar(g, gp(3, r-h), gp(3, r+h)); return 1; }
        if (t < 86) { if (r < 1 || r > 6) return 0; g->ns = 1; g->a[0] = g->b[0] = gp(3, r); g->r[0] = 53; g->ri = 27; return 1; }
        if (t < 93) { L = 1 + rnd(s, 2); if (r + L*1 > 7) return 0; bar(g, gp(3-L, r), gp(3+L, r)); bar(g, gp(3, r), gp(3, r+L)); return 1; }     /* T */
        L = 1 + rnd(s, 2); if (r + L > 7) return 0; bar(g, gp(3, r), gp(3-L, r+L)); bar(g, gp(3, r), gp(3+L, r+L)); if (rnd(s, 2)) bar(g, gp(3-L, r+L), gp(3+L, r+L)); return 1;
    }
    c = rnd(s, 7);
    if (t < 26) { L = 1 + rnd(s, 3); if (c+L > 6) return 0; bar(g, gp(c, r), gp(c+L, r)); return 1; }
    if (t < 56) { L = 1 + rnd(s, 4); if (r+L > 7) return 0; bar(g, gp(c, r), gp(c, r+L)); return 1; }
    if (t < 80) { L = 1 + rnd(s, 3); if (r+L > 7 || c+L > 6) return 0; if (rnd(s, 2)) bar(g, gp(c, r), gp(c+L, r+L)); else bar(g, gp(c+L, r), gp(c, r+L)); return 1; }
    if (tier < 2) return 0;
    if (t < 88) { int L2 = 1 + rnd(s, 2); L = 1 + rnd(s, 2); if (c+L > 6 || r+L2 > 7) return 0; bar(g, gp(c, r), gp(c, r+L2)); bar(g, rnd(s, 2) ? gp(c, r) : gp(c, r+L2), gp(0, 0)); g->b[1] = g->a[1]; g->b[1].x += 40*L; return 1; }
    if (t < 94) { double h = rnd(s, 2) ? 1 : 1.2; if (c < 1 || c > 5 || r < 1 || r > 6) return 0; bar(g, gp(c-h, r), gp(c+h, r)); bar(g, gp(c, r-h), gp(c, r+h)); return 1; }
    if (c < 1 || c > 5 || r < 1 || r > 6) return 0;
    g->ns = 1; g->a[0] = g->b[0] = gp(c, r); g->r[0] = 53; g->ri = 27; return 1;
}
static int same(const GPl *a, const GPl *b)
{
    int k; if (a->ns != b->ns || a->ri != b->ri) return 0;
    for (k = 0; k < a->ns; k++) {
        int u = hypot(a->a[k].x-b->a[k].x, a->a[k].y-b->a[k].y) + hypot(a->b[k].x-b->b[k].x, a->b[k].y-b->b[k].y) < 1;
        int v = hypot(a->a[k].x-b->b[k].x, a->a[k].y-b->b[k].y) + hypot(a->b[k].x-b->a[k].x, a->b[k].y-b->a[k].y) < 1;
        if (!u && !v) return 0;
    }
    return 1;
}

/* Bytes zusammenstellen; Rueckgabe Laenge, 0 = unbrauchbar */
static int build(const Design *D, unsigned *s, int empties, int hidden, byte *out)
{
    P2 pt[MAX_HOLES+24]; int np = 0, nh, i, k, c, r, screw[8][7], E = 0, tot = 0, n = 0, tries; byte has[MAX_HOLES]; byte cov[MAX_HOLES];
    memset(screw, 0, sizeof screw);
#define IDX(q) screw[(int)rint(((q).y-40)/40)][(int)rint(((q).x-30)/40)]
    for (i = 0; i < D->n; i++) for (k = 0; k < D->p[i].ns; k++) {
        const GPl *g = &D->p[i];
        if (g->ri) {
            int m = rnd(s, 3); P2 q[4]; int z;
            for (z = 0; z < 4; z++) { q[z] = g->a[0]; if (z < 2) q[z].x += z ? 40 : -40; else q[z].y += z == 2 ? -40 : 40; if (!ongrid(q[z])) return 0; }
            if (m != 1) IDX(q[0]) = IDX(q[1]) = 1; if (m) IDX(q[2]) = IDX(q[3]) = 1;
        } else { if (ongrid(g->a[k])) IDX(g->a[k]) = 1; if (ongrid(g->b[k])) IDX(g->b[k]) = 1; if (!ongrid(g->a[k])) { P2 q = g->a[k]; q.x = (g->a[k].x+g->b[k].x)/2; q.y = (g->a[k].y+g->b[k].y)/2; if (ongrid(q)) IDX(q) = 1; } }
    }
    /* einige Kreuzungen zusaetzlich verschrauben, gespiegelt */
    for (r = 0; r < 8; r++) for (c = 0; c < 4; c++) if (!screw[r][c] && !screw[r][6-c]) {
        P2 q = gp(c, r); int u = 0; for (i = 0; i < D->n; i++) if (pdist(&D->p[i], q) < -10) u++;
        if (u >= 2 && rnd(s, 100) < 55) screw[r][c] = screw[r][6-c] = 1;
    }
    for (r = 0; r < 8; r++) for (c = 0; c < 7; c++) if (screw[r][c]) { P2 q = gp(c, r); int u = 0;
        for (i = 0; i < D->n; i++) { double d = pdist(&D->p[i], q); if (d < -10) u++; else if (d < 7.5) return 0; }
        if (!u) continue; if (np >= 20) return 0; pt[np] = q; has[np] = 1; cov[np++] = 1; tot++; }
    /* freie Loecher */
    for (tries = 0; E < empties && tries < 300; tries++) {
        P2 q; int u = 0, bad = 0; q = gp(rnd(s, 7), rnd(s, 8)); if (rnd(s, 3) == 0) q.x = 150;
        for (i = 0; i < np; i++) if (hypot(pt[i].x-q.x, pt[i].y-q.y) < 30) bad = 1;
        for (i = 0; i < D->n; i++) if (pdist(&D->p[i], q) < 7) u = 1;
        if (bad || u) continue;
        pt[np] = q; has[np] = 0; cov[np++] = 0; E++;
        q = mir(q);
        for (i = 0; i < np; i++) if (hypot(pt[i].x-q.x, pt[i].y-q.y) < 30) bad = 1;
        for (i = 0; i < D->n; i++) if (pdist(&D->p[i], q) < 7) bad = 1;
        if (!bad && E < empties) { pt[np] = q; has[np] = 0; cov[np++] = 0; E++; }
    }
    if (E < empties) return 0;
    for (tries = 0; hidden > 0 && tries < 200; tries++) {
        P2 q = gp(rnd(s, 7), rnd(s, 8)); int bad = 0, u = 0;
        for (i = 0; i < np; i++) if (hypot(pt[i].x-q.x, pt[i].y-q.y) < 30) bad = 1;
        for (i = 0; i < D->n; i++) if (pdist(&D->p[i], q) < -10) u = 1;
        if (bad || !u) continue;
        pt[np] = q; has[np] = 0; cov[np++] = 2 + (rnd(s, 3) == 0); hidden--;
    }
    /* Platz fuer das Loch, das der Specht bohren kann */
    for (tries = 0; tries < 400; tries++) {
        P2 q; int bad = 0; q.x = 30+20*rnd(s, 13); q.y = 30+20*rnd(s, 16);
        for (i = 0; i < np; i++) if (hypot(pt[i].x-q.x, pt[i].y-q.y) < 30) bad = 1;
        for (i = 0; i < D->n; i++) if (pdist(&D->p[i], q) < 8) bad = 1;
        if (!bad) { pt[np] = q; has[np] = 0; cov[np++] = 0; break; }
    }
    if (tries == 400) return 0;
    nh = np; if (nh > MAX_HOLES) return 0;
    {   /* Hoelzer */
        byte body[1500]; int m = 0, z;
        for (i = 0; i < D->n; i++) {
            const GPl *g = &D->p[i]; double A = 0, X = 0, Y = 0, I = 0; int nhp = 0, scr = 0, kpos;
            for (k = 0; k < g->ns; k++) { double L = hypot(g->a[k].x-g->b[k].x, g->a[k].y-g->b[k].y), a = L*2*g->r[k] + M_PI*(g->r[k]*g->r[k]-g->ri*g->ri);
                A += a; X += a*(g->a[k].x+g->b[k].x)/2; Y += a*(g->a[k].y+g->b[k].y)/2; }
            X /= A; Y /= A;
            for (k = 0; k < g->ns; k++) { double L = hypot(g->a[k].x-g->b[k].x, g->a[k].y-g->b[k].y), rr = g->r[k], a = L*2*rr + M_PI*(rr*rr-g->ri*g->ri), l = L + 1.5*rr;
                double mx = (g->a[k].x+g->b[k].x)/2-X, my = (g->a[k].y+g->b[k].y)/2-Y;
                I += a*(L ? (l*l+4*rr*rr)/12 : (rr*rr+g->ri*g->ri)/2) + a*(mx*mx+my*my); }
            I /= A;
            body[m++] = g->color; body[m++] = g->ri;
            z = (int) rint(X*16); body[m++] = z & 255; body[m++] = z >> 8; z = (int) rint(Y*16); body[m++] = z & 255; body[m++] = z >> 8;
            z = (int) rint(I); body[m++] = z & 255; body[m++] = z >> 8;
            body[m++] = g->ns;
            for (k = 0; k < g->ns; k++) { int e; for (e = 0; e < 2; e++) { P2 q = e ? g->b[k] : g->a[k]; int f;
                    for (f = 0; f < np && hypot(pt[f].x-q.x, pt[f].y-q.y) > .5; f++) ; if (f == np) { if (np >= MAX_HOLES+24) return 0; pt[np++] = q; } body[m++] = f; } body[m++] = (int) g->r[k]; }
            kpos = m++;
            for (z = 0; z < nh; z++) if (cov[z] != 3 && pdist(g, pt[z]) < -10) { if (nhp == MAX_PH) return 0; body[m++] = z; nhp++; scr += has[z]; }
            body[kpos] = nhp; if (scr < 2) return 0;
        }
        out[n++] = np; out[n++] = nh; out[n++] = nh-1;
        for (z = 0; z < np; z++) { out[n++] = (int) rint(pt[z].x/2); out[n++] = (int) rint(pt[z].y/2); }
        for (z = 0; z < nh; z++) out[n++] = has[z];
        out[n++] = D->n; memcpy(out+n, body, m); n += m;
    }
    return n;
}

/* Farbreihen 2 .. 8 der Palette (make_sprites.py) */
static int design(Design *D, unsigned *s, int planks, int tier)
{
    int i, t; D->n = 0;
    for (t = 0; t < 200 && D->n < planks; t++) {
        GPl g, h; int self = rnd(s, 100) < 45 || D->n == planks-1, ok = 1, pos;
        if (!shape(&g, s, tier, self)) continue;
        if (!self) { h = g; for (i = 0; i < g.ns; i++) { h.a[i] = mir(g.a[i]); h.b[i] = mir(g.b[i]); } if (same(&g, &h)) continue; }
        for (i = 0; i < D->n; i++) if (same(&D->p[i], &g) || (!self && same(&D->p[i], &h))) ok = 0;
        if (!ok) continue;
        g.color = 2 + rnd(s, 7); h.color = g.color;
        pos = rnd(s, D->n+1); memmove(&D->p[pos+1], &D->p[pos], (D->n-pos)*sizeof(GPl)); D->p[pos] = g; D->n++;
        if (!self) { memmove(&D->p[pos+1], &D->p[pos], (D->n-pos)*sizeof(GPl)); D->p[pos] = h; D->n++; }
    }
    return D->n == planks;
}

typedef struct { byte d[1600]; int len, sol, luck, exp, planks, screws, score; } Lvl;
static struct Shared { Lvl lv[NUM_LEVELS]; int next; } *sh;    /* gemeinsam fuer alle Prozesse */
#define lv sh->lv

static void make(int L, Pool *P)
{
    static const byte pl[NUM_LEVELS] = { 2,2,3,3,4,4,5,5, 5,5,6,6,6,6,7,6, 7,7,7,8,7,8,8,8, 8,8,9,8,9,9,9,9, 9,10,9,10,10,10,10,11, 10,11,11,11,11,12,12,12 };
    unsigned s = 4711 + L*7919; int good = 0, tier = L < 6 ? 1 : 2, tries = 0; Lvl best; double secs = L < 8 ? 3 : L < 24 ? 12 : 26;
    struct timespec t0, t1; best.score = -1; clock_gettime(CLOCK_MONOTONIC, &t0);
    for (;;) {
        Design D; Lvl c; World st; byte sol[256]; int cross, i, k, want;
        clock_gettime(CLOCK_MONOTONIC, &t1); if (t1.tv_sec-t0.tv_sec > secs && best.score >= 0) break;
        if (t1.tv_sec-t0.tv_sec > 90) break;
        if (!design(&D, &s, pl[L], tier)) continue;
        c.len = build(&D, &s, L < 3 ? 2 : (rnd(&s, 3) ? 2 : L < 20 ? 3 : 1), L < 5 ? 0 : rnd(&s, 3), c.d); if (!c.len) continue;
        /* liegen genug Hoelzer uebereinander, und ist das Brett gut gefuellt? */
        LoadLevel(c.d); st = wd;
        for (c.screws = 0, i = 0; i < wd.nHole; i++) c.screws += wd.has[i];
        for (cross = 0, i = 0; i < wd.nPlank; i++) cross += wd.pl[i].nPin;
        if (L > 3 && cross < c.screws + pl[L]/3) continue;
        if (settle() != 1 && 0) continue;
        want = L < 8 ? 300 : 700;
        c.sol = solve(P, &st, want, sol, &c.exp); if (!c.sol || c.sol > 40) continue;
        if (L < 2 && c.sol > 4) continue;
        if (c.sol < pl[L]*(L < 6 ? 1 : 1.15)) continue;
        c.luck = luck(&st, c.sol);
        if (L < 4 && c.luck < 40) continue;
        c.planks = pl[L];
        c.score = (L < 4 ? 0 : (100-c.luck)*2) + c.sol*4 + cross*2 + (c.exp > 60 ? 60 : c.exp)/2;
        if (L >= 4 && L < 18) {         /* sanft anfangen: nicht zu lang */
            int goal = pl[L] * 13 / 10 + (L > 8) * (L - 8) / 2 + 1;
            c.score = 200 - 8*abs(c.sol-goal) + cross*3;
        }
        if (c.score > best.score) {     /* geht es auch kuerzer? */
            byte s2[256]; int n2, e2; sWeight = 4; n2 = solve(P, &st, want*2, s2, &e2); sWeight = 2;
            if (n2 && n2 < c.sol) { c.sol = n2; memcpy(sol, s2, n2*2); }
        }
        c.d[c.len++] = c.sol; wd = st;
        for (i = 0; i < c.sol; i++) {   /* dazu, wie viele Hoelzer dann noch da sind */
            MoveScrew(sol[2*i], sol[2*i+1]); settle();
            c.d[c.len++] = sol[2*i]; c.d[c.len++] = sol[2*i+1]; c.d[c.len++] = PlanksLeft();
        }
        good++; if (c.score > best.score) best = c;
    }
    lv[L] = best;
    fprintf(stderr, "Brett %2d: %2d Hoelzer %2d Schrauben, Loesung %2d Zuege, Glueck %3d%%, Suche %4d, aus %d\n", L+1, best.planks, best.screws, best.sol, best.luck, best.exp, good);
}
static int cmp(const void *a, const void *b) { const Lvl *x = a, *y = b; int u = x->planks*12+x->sol*4-x->luck/2, v = y->planks*12+y->sol*4-y->luck/2; return u-v; }
#endif

#if defined(__WATCOMC__) || defined(PRUEF)
#include "level.tmp"
/* Loesungen nachspielen; dabei eine Pruefsumme ueber alle Lagen bilden */
int main(int argc, char **argv)
{
    int L, i, m, n, bad = 0; const byte *d; dword sum = 0;
    for (L = 0; L < NUM_LEVELS; L++) {
        d = LoadLevel(levels[L]); n = *d++;
        for (m = 0; m < n; m++, d += 3) {
            if (!wd.has[d[0]] || Blocker(d[1]) != NO_HOLE) { printf("Brett %d Zug %d geht nicht\n", L+1, m+1); bad++; break; }
            MoveScrew(d[0], d[1]); settle();
            if (PlanksLeft() != d[2]) { printf("Brett %d Zug %d: falsche Zahl\n", L+1, m+1); bad++; }
            for (i = 0; i < wd.nPlank; i++) if (wd.pl[i].on) sum = sum*31 + (dword) wd.pl[i].x + (dword) wd.pl[i].y*7 + (dword) wd.pl[i].ang;
        }
        if (PlanksLeft()) { printf("Brett %d nicht geloest\n", L+1); bad++; }
    }
    printf("%d Bretter, %d Fehler, Pruefsumme %08lx\n", NUM_LEVELS, bad, (unsigned long) sum);
    return bad != 0;
}
#else
#ifdef NEU
#include "level.tmp"
/* dieselben Bretter mit geaenderter Physik neu loesen */
static void again(int L, Pool *P)
{
    Lvl *c = &lv[L]; World st; byte s1[256], s2[256]; int n1, n2, i, e; const byte *d;
    d = LoadLevel(levels[L]); st = wd; c->len = d - levels[L]; memcpy(c->d, levels[L], c->len);
    c->planks = wd.nPlank; for (c->screws = i = 0; i < wd.nHole; i++) c->screws += wd.has[i];
    sWeight = 2; n1 = solve(P, &st, 6000, s1, &e); sWeight = 4; n2 = solve(P, &st, 3000, s2, &e);
    if (n2 && (!n1 || n2 < n1)) { n1 = n2; memcpy(s1, s2, n2*2); }
    c->sol = n1; c->d[c->len++] = n1; wd = st;
    for (i = 0; i < n1; i++) { MoveScrew(s1[2*i], s1[2*i+1]); settle(); c->d[c->len++] = s1[2*i]; c->d[c->len++] = s1[2*i+1]; c->d[c->len++] = PlanksLeft(); }
    fprintf(stderr, "Brett %2d: %s %d Zuege\n", L+1, n1 && n1 <= 48 ? "geloest," : "NICHT GELOEST", n1);
}
#define make again
#endif
static void worker(void)
{
    Pool P; int L; P.n = malloc(sizeof(Node)*MAXN); P.hash = malloc(sizeof(int)*HSZ);
    while ((L = __sync_fetch_and_add(&sh->next, 1)) < NUM_LEVELS) make(L, &P);
}
int main(int argc, char **argv)
{
    int i, k, n = 0;
    sh = mmap(0, sizeof *sh, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    for (i = 0; i < 2; i++) if (!fork()) { worker(); _exit(0); }
    while (wait(0) > 0) ;
#ifndef NEU
    qsort(lv, NUM_LEVELS, sizeof(Lvl), cmp);
#endif
    puts("/***********************************************************************\n *\n *  PROJEKT:   Schraubenspecht 1.0 fuer FreeGEOS\n *  DATEI:     srlevel.goh  -  die 48 Bretter samt Loesungen\n *\n *  ERZEUGT von tools/level.c - nicht von Hand aendern.\n *  Aufbau siehe LoadLevel in srphysik.goh; am Ende stehen die Zahl der\n *  Zuege und die Zuege selbst: von Loch, nach Loch, dann noch\n *  uebrige Hoelzer.\n *\n ***********************************************************************/\n");
    printf("#define NUM_LEVELS  %d\n\n@start LevelsA, data;\n\n", NUM_LEVELS);
    for (i = 0; i < NUM_LEVELS; i++) {
        if (i == 24) puts("@end LevelsA;\n\n@start LevelsB, data;\n");  /* kleine Bloecke */
        if (i == 38) puts("@end LevelsB;\n\n@start LevelsC, data;\n");
        printf("/* %d Hoelzer, %d Schrauben, %d Zuege */\n@chunk byte Lv%02d[] = {", lv[i].planks, lv[i].screws, lv[i].sol, i+1);
        for (k = 0; k < lv[i].len; k++) printf("%s%d%s", k % 20 ? "" : "\n    ", lv[i].d[k], k < lv[i].len-1 ? "," : "");
        puts("\n};\n"); n += lv[i].len;
    }
    puts("@end LevelsC;\n\nstatic const optr levelTab[NUM_LEVELS] = {");
    for (i = 0; i < NUM_LEVELS; i++) printf("%s@Lv%02d%s", i % 8 ? " " : "    ", i+1, i == NUM_LEVELS-1 ? "\n};\n" : i % 8 == 7 ? ",\n" : ",");
    fprintf(stderr, "%d Bytes\n", n);
    return 0;
}
#endif
