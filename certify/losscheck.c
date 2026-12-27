/* losscheck: checks a certificate that a four-suit Spider deal cannot be won. C99, standard library only, one file.
 *
 *     cc -O2 -std=c99 -o losscheck losscheck.c        losscheck [-u] [-p K/N] FILE   (exit 0: accepted; 1: rejected; 2: cannot read)
 *
 * Format (text): "spiderloss 1", "claim no-event" or "claim no-win", "deck <208 characters>", then for each stock stage s = 0, 1, ...: "stage s COUNT" and COUNT
 * positions, last line "end". A position is ten fields separated by '/', each "<face-down count>|<cards bottom first>".
 *
 * What is checked, and why it is a proof. Let L(s) be the positions listed for stage s (s stock rows dealt).
 *   1. The deal itself is in L(0), or the stuck rule condemns it.
 *   2. From every position in L(s) all legal play inside stage s is walked. A position is not walked further only if the stuck rule condemns it.
 *      Each position that arises by dealing row s + 1 must be in L(s + 1) or be condemned.
 *   3. No walked position is won; with "claim no-event" no walked move or deal empties a column or completes a run.
 * By induction on the moves every position reachable from the deal is walked or comes after a condemned one, so no line wins. The lists are only hints: a
 * missing or damaged entry can make a check fail, never succeed. Every entry is checked alone, so work can be split: -p K/N does part K of N; the proof is complete when all N parts accept.
 *
 * Stuck rule (docs/proofs.md, structural certificate): applies to positions without an empty column; if it holds, no column can ever be emptied and no run completed.
 * -u switches the stuck rule off: nothing is dropped, the list must then hold every reachable position, and the proof rests on the move rules and complete comparison alone.
 * Symmetry: with the stock used up, column order is irrelevant; positions are then compared with their columns sorted. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char u8;
typedef struct { u8 n[10], down[10], c[10][104]; } Pos;      /* cards: 16 * suit + rank, ace 1 .. king 13 */
enum { KEY = 124 };                                            /* 10 lengths, 10 face-down counts, up to 104 cards */
static u8 stock[5][10];
static int noevent, unpruned;
static const char *RANK = "A23456789TJQK", *SUIT = "CDHS";

static void reject(const char *why) { printf("REJECTED: %s\n", why); exit(1); }
static int card(const char *s) {
    const char *r = s[0] ? strchr(RANK, s[0]) : 0, *u = s[0] && s[1] ? strchr(SUIT, s[1]) : 0;
    return r && u ? (int)(u - SUIT) * 16 + (int)(r - RANK) + 1 : 0;
}

/* --- set of positions: open addressing, complete keys compared --------------------------------------------------- */
typedef struct { u8 *key; unsigned *slot; size_t n, cap, slots; } Set;
static size_t hash(const u8 *k) { unsigned long long h = 1469598103934665603ULL; int i; for (i = 0; i < KEY; i++) h = (h ^ k[i]) * 1099511628211ULL; return (size_t)(h ^ h >> 31); }
static void *grow(void *p, size_t bytes) { p = realloc(p, bytes); if (!p) { puts("out of memory"); exit(2); } return p; }
static void clear(Set *s) { if (!s->slots) { s->slots = 1024; s->slot = grow(0, s->slots * sizeof(unsigned)); } memset(s->slot, 0, s->slots * sizeof(unsigned)); s->n = 0; }
static size_t find(const Set *s, const u8 *k) { size_t j = hash(k) & (s->slots - 1); while (s->slot[j] && memcmp(s->key + (size_t)(s->slot[j] - 1) * KEY, k, KEY)) j = (j + 1) & (s->slots - 1); return j; }
static int has(const Set *s, const u8 *k) { return s->slots && s->slot[find(s, k)] != 0; }
static void add(Set *s, const u8 *k) {
    size_t j = find(s, k), i;
    if (s->slot[j]) return;
    if (s->n == s->cap) { s->cap = s->cap ? 2 * s->cap : 1024; s->key = grow(s->key, s->cap * KEY); }
    memcpy(s->key + s->n * KEY, k, KEY); s->slot[j] = (unsigned)++s->n;
    if (2 * s->n > s->slots) {
        s->slots *= 2; s->slot = grow(s->slot, s->slots * sizeof(unsigned)); memset(s->slot, 0, s->slots * sizeof(unsigned));
        for (i = 0; i < s->n; i++) s->slot[find(s, s->key + i * KEY)] = (unsigned)i + 1;
    }
}
static const Pos *cmpPos;
static int byColumn(const void *a, const void *b) {
    const int x = *(const int *)a, y = *(const int *)b;
    if (cmpPos->n[x] != cmpPos->n[y]) return cmpPos->n[x] - cmpPos->n[y];
    if (cmpPos->down[x] != cmpPos->down[y]) return cmpPos->down[x] - cmpPos->down[y];
    return memcmp(cmpPos->c[x], cmpPos->c[y], cmpPos->n[x]);
}
static void pack(const Pos *p, int stage, u8 *k) {
    int o[10], i, at = 20;
    for (i = 0; i < 10; i++) o[i] = i;
    if (stage == 5) { cmpPos = p; qsort(o, 10, sizeof(int), byColumn); }
    memset(k, 0, KEY);
    for (i = 0; i < 10; i++) { k[i] = p->n[o[i]]; k[10 + i] = p->down[o[i]]; memcpy(k + at, p->c[o[i]], p->n[o[i]]); at += p->n[o[i]]; }
}
static void unpack(const u8 *k, Pos *p) { int i, at = 20; for (i = 0; i < 10; i++) { p->n[i] = k[i]; p->down[i] = k[10 + i]; memcpy(p->c[i], k + at, k[i]); at += k[i]; } }

/* --- the stuck rule ------------------------------------------------------------------------------------------------ */
static int stuck(const Pos *p, int stage) {
    if (unpruned) return 0;
    /* keep: cards that have not been set free, bottom first; dealt[][] marks those from later stock rows; freed[suit]: ranks set free */
    u8 keep[10][110], dealt[10][110]; int m[10], c, i, j, row; unsigned freed[4] = {0, 0, 0, 0}, any = 0;
    for (c = 0; c < 10; c++) { if (!p->n[c]) return 0; m[c] = p->n[c]; memcpy(keep[c], p->c[c], (size_t)m[c]); memset(dealt[c], 0, sizeof dealt[c]); }
    for (row = stage;; row++) {
        int again = 1;
        while (again) {
            unsigned landing = any;                              /* ranks that may lie open somewhere */
            again = 0;
            for (c = 0; c < 10; c++) if (m[c]) landing |= 1u << (keep[c][m[c] - 1] & 15);
            for (c = 0; c < 10; c++) {
                int cut = -1;
                for (i = m[c] - 1; i >= 0; i--) {                /* can keep[c][i] and all above it be one suited run? */
                    const int x = keep[c][i], r = x & 15; unsigned need;
                    if (i + 1 < m[c]) {
                        const int y = keep[c][i + 1];
                        if (x >> 4 != y >> 4 || (y & 15) >= r) break;
                        need = (1u << r) - (2u << (y & 15));      /* ranks strictly between them */
                        if (need && (!dealt[c][i + 1] || (freed[x >> 4] & need) != need)) break;
                    }
                    if (r == 13) {                               /* a king stays, but the run could be completed on it */
                        need = (1u << (keep[c][m[c] - 1] & 15)) - 2;
                        if ((freed[x >> 4] & need) == need) return 0;
                        break;
                    }
                    if (landing >> (r + 1) & 1) cut = i;
                }
                if (cut >= 0) { for (j = cut; j < m[c]; j++) { freed[keep[c][j] >> 4] |= 1u << (keep[c][j] & 15); any |= 1u << (keep[c][j] & 15); } m[c] = cut; again = 1; }
            }
        }
        for (c = 0; c < 10; c++) if (!m[c]) return 0;
        if (row == 5) return 1;
        for (c = 0; c < 10; c++) { dealt[c][m[c]] = 1; keep[c][m[c]++] = stock[row][c]; }
    }
}

/* --- legal play ---------------------------------------------------------------------------------------------------- */
static int settle(Pos *p, int c) {                               /* take off a finished run, then turn up a card; 1 if a run left */
    int i, done = p->n[c] - p->down[c] >= 13;
    for (i = 1; done && i <= 13; i++) done = p->c[c][p->n[c] - i] == (p->c[c][p->n[c] - 1] & 48) + i;
    if (done) p->n[c] -= 13;
    if (p->n[c] && p->n[c] == p->down[c]) p->down[c]--;
    return done;
}
static int cards(const Pos *p) { int c, s = 0; for (c = 0; c < 10; c++) s += p->n[c]; return s; }

static Set list[6], seen;
static size_t walked, condemned;
/* walk stage s from listed positions [from, to) */
static void walk(int s, size_t from, size_t to) {
    size_t i; u8 k[KEY]; Pos p, q; int f, t, n, c;
    clear(&seen);
    for (i = from; i < to; i++) add(&seen, list[s].key + i * KEY);
    for (i = 0; i < seen.n; i++) {
        unpack(seen.key + i * KEY, &p); walked++;
        if (stuck(&p, s)) { condemned++; continue; }
        if (s == 5 && cards(&p) == 0) reject("a won position is reachable");
        for (c = 0; c < 10 && p.n[c]; c++) {}
        if (s < 5 && c == 10) {
            int run = 0;
            q = p; for (c = 0; c < 10; c++) q.c[c][q.n[c]++] = stock[s][c];
            for (c = 0; c < 10; c++) run |= settle(&q, c);
            if (run && noevent) reject("a stock row completes a run");
            pack(&q, s + 1, k);
            if (!has(&list[s + 1], k) && !stuck(&q, s + 1)) reject("a position after a stock row is neither listed nor condemned");
        }
        for (f = 0; f < 10; f++) for (n = 1; n <= p.n[f] - p.down[f]; n++) {
            const int head = p.c[f][p.n[f] - n];
            if (n > 1 && p.c[f][p.n[f] - n + 1] != head - 1) break;   /* not one suited run any more */
            for (t = 0; t < 10; t++) {
                int run;
                if (t == f || (p.n[t] && (p.c[t][p.n[t] - 1] & 15) != (head & 15) + 1)) continue;
                q = p; memcpy(q.c[t] + q.n[t], q.c[f] + q.n[f] - n, (size_t)n); q.n[t] += (u8)n; q.n[f] -= (u8)n;
                settle(&q, f); run = settle(&q, t);
                if (noevent && (run || !q.n[f])) reject("a move empties a column or completes a run");
                pack(&q, s, k); add(&seen, k);
            }
        }
    }
}

static int readPos(const char *line, Pos *p) {
    int c, x; char *e;
    for (c = 0; c < 10; c++) {
        long d = strtol(line, &e, 10);
        if (e == line || *e != '|' || d < 0) return 0;
        line = e + 1; p->n[c] = 0;
        while ((x = card(line)) != 0) { if (p->n[c] >= 104) return 0; p->c[c][p->n[c]++] = (u8)x; line += 2; }
        if (d > p->n[c] || (p->n[c] && d == p->n[c])) return 0;
        p->down[c] = (u8)d;
        if (*line != (c < 9 ? '/' : '\n')) return 0;
        line++;
    }
    return 1;
}
int main(int argc, char **argv) {
    char line[4096], deck[300]; int part = 0, parts = 1, i, s, stages = 0, count[64] = {0}; Pos p; u8 k[KEY]; FILE *f; size_t n, j, batch = 0;
    if (argc > 1 && !strcmp(argv[1], "-u")) { unpruned = 1; argv++; argc--; }
    if (argc == 4 && !strcmp(argv[1], "-p")) { if (sscanf(argv[2], "%d/%d", &part, &parts) != 2 || part < 0 || parts < 1 || part >= parts) return 2; argv += 2; argc -= 2; }
    if (argc != 2 || !(f = fopen(argv[1], "r"))) { puts("usage: losscheck [-u] [-p K/N] FILE"); return 2; }
    if (!fgets(line, sizeof line, f) || strcmp(line, "spiderloss 1\n")) reject("not a certificate");
    if (!fgets(line, sizeof line, f)) reject("no claim");
    if (!strcmp(line, "claim no-event\n")) noevent = 1; else if (strcmp(line, "claim no-win\n")) reject("unknown claim");
    if (!fgets(line, sizeof line, f) || sscanf(line, "deck %299s", deck) != 1 || strlen(deck) != 208) reject("bad deck line");
    memset(&p, 0, sizeof p);
    for (i = 0; i < 104; i++) {
        const int x = card(deck + 2 * i);
        if (!x || ++count[x] > 2) reject("not two decks of cards");
        if (i < 54) p.c[i % 10][p.n[i % 10]++] = (u8)x; else stock[(i - 54) / 10][(i - 54) % 10] = (u8)x;
    }
    for (i = 0; i < 10; i++) p.down[i] = (u8)(p.n[i] - 1);
    for (s = 0; s < 6; s++) clear(&list[s]);
    while (fgets(line, sizeof line, f) && strcmp(line, "end\n")) {
        Pos q;
        if (sscanf(line, "stage %d %zu", &s, &n) != 2 || s != stages || s > 5) reject("stages out of order");
        for (j = 0; j < n; j++) { memset(&q, 0, sizeof q); if (!fgets(line, sizeof line, f) || !readPos(line, &q) || cards(&q) > 54 + 10 * s) reject("bad position"); pack(&q, s, k); add(&list[s], k); }
        stages++;
    }
    if (strcmp(line, "end\n")) reject("file is cut short");
    fclose(f);
    pack(&p, 0, k);
    if (!has(&list[0], k) && !stuck(&p, 0)) reject("the deal itself is not covered");
    for (s = 0; s < stages; s++) for (j = 0; j < list[s].n; j += 64, batch++) {   /* neighbours in the list share work */
        if ((int)(batch % (size_t)parts) == part) walk(s, j, j + 64 < list[s].n ? j + 64 : list[s].n);
    }
    printf("ACCEPTED%s%s: %s; positions walked %zu, condemned by the stuck rule %zu\n", unpruned ? " without any pruning rule" : "", parts > 1 ? " (this part only)" : "", noevent ? "no column can be emptied and no run completed, so the deal is lost" : "no line wins", walked, condemned);
    return 0;
}
