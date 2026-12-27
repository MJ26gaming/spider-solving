/* winless: proves that a deal of four-suit Spider cannot be won, from the deck alone. C99, standard library only; shares no code with the search programs.
 *
 *   winless DECK [-f FROM] [-b BUDGET] [-p I/N] [-m MILLIONS]      ACCEPTED if every line of play is shown to fail; exit 0
 *   winless DECK -a "MOVES" [...]                              the same for the position after the given legal moves, e.g. "981 D 751"; says nothing about the deal
 *   winless -r [-b BUDGET] < "deck moves"                          self-test: applies the rule to every position of a winning line; none may be called lost
 *
 * All legal play is followed (rules spider4-strict-v1). A position is dropped only when the relaxed game below cannot be won from it, or no legal move is left.
 * With -p the work after the second stock row is split; the proof needs all N parts.
 *
 * The relaxed game (docs/proofs.md, support certificate, order rule). A card is "fixed" until a player's move lifts it, then "loose". The relaxed state is: the fixed cards of every column, bottom first, each face down, face up, or dealt;
 * the number of stock rows left; the number of finished runs of each suit. All other cards in play are loose, and we only ask for each of them to have a place:
 * a loose card lies on a card of the next rank that is loose, or the last fixed layout card of its column, or a fixed dealt card, one card per place, or on the floor of a column whose layout cards have all left. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { DOWN, UP, DEALT };                 /* kinds of fixed cards */
enum { LOST, OPEN, UNSURE };
typedef struct { uint8_t n[10], c[10][64], kind[10][64], rows, done[4]; } Rel;   /* relaxed state */
typedef struct { uint8_t n[10], down[10], c[10][104], rows, done[4]; } Pos;      /* real position */
#define SUIT(x) ((x) >> 4)
#define RANK(x) ((x) & 15)
static uint8_t deck[104];
static long budget0 = 20000, tests, lostTests, walked, unsure;
static int from = 4;

/* ---- table of byte strings with a value; compares whole keys; may be emptied at any time ---- */
typedef struct { uint64_t *slot; size_t cap, used, clears; uint8_t *mem; size_t size, top; } Table;
static void tinit(Table *t, size_t cap, size_t bytes) { t->cap = cap; t->used = t->top = t->clears = 0; t->size = bytes; t->slot = calloc(cap, 8); t->mem = malloc(bytes); if (!t->slot || !t->mem) { puts("out of memory"); exit(3); } t->top = 1; }
static void tclear(Table *t) { memset(t->slot, 0, t->cap * 8); t->used = 0; t->top = 1; ++t->clears; }
static uint64_t hash(const uint8_t *k, int n) { uint64_t h = 0x9ae16a3b2f90404full; for (int i = 0; i < n; ++i) h = (h ^ k[i]) * 0x100000001b3ull; return h ^ h >> 32; }
/* returns the address of the value byte, or NULL if absent; with add != 0 inserts (value 0) and sets *fresh */
static uint8_t *tfind(Table *t, const uint8_t *k, int n, int add, int *fresh) {
    size_t i = hash(k, n) & (t->cap - 1);
    if (fresh) *fresh = 0;
    for (; t->slot[i]; i = (i + 1) & (t->cap - 1)) { uint8_t *e = t->mem + t->slot[i]; int len = e[1] | e[2] << 8; if (len == n && !memcmp(e + 3, k, (size_t)n)) return e; }
    if (!add) return NULL;
    if (t->used * 2 >= t->cap || t->top + (size_t)n + 3 > t->size) return NULL;
    uint8_t *e = t->mem + t->top; e[0] = 0; e[1] = (uint8_t)n; e[2] = (uint8_t)(n >> 8); memcpy(e + 3, k, (size_t)n); t->slot[i] = t->top; t->top += (size_t)n + 3; ++t->used; if (fresh) *fresh = 1;
    return e;
}
static Table memo;

static int part_cmp(const void *a, const void *b) { return memcmp(a, b, 130); }
static int relkey(const Rel *s, uint8_t *k) {
    uint8_t part[10][130]; memset(part, 0, sizeof part);
    for (int c = 0; c < 10; ++c) { part[c][0] = s->n[c]; for (int i = 0; i < s->n[c]; ++i) part[c][1 + i] = (uint8_t)(s->c[c][i] | s->kind[c][i] << 6); }
    if (!s->rows) qsort(part, 10, 130, part_cmp);          /* columns are alike once the stock is gone */
    int n = 0; k[n++] = s->rows; for (int u = 0; u < 4; ++u) k[n++] = s->done[u];
    for (int c = 0; c < 10; ++c) { memcpy(k + n, part[c], (size_t)part[c][0] + 1); n += part[c][0] + 1; }
    return n;
}
static int bare(const Rel *s, int c) { return !s->n[c] || s->kind[c][0] == DEALT; }  /* the layout cards have left: a floor */
/* loose cards by suit and rank */
static void loose(const Rel *s, int l[4][14]) {
    for (int u = 0; u < 4; ++u) for (int r = 1; r <= 13; ++r) l[u][r] = 2 - s->done[u];
    for (int i = 104 - 10 * s->rows; i < 104; ++i) --l[SUIT(deck[i])][RANK(deck[i])];
    for (int c = 0; c < 10; ++c) for (int i = 0; i < s->n[c]; ++i) --l[SUIT(s->c[c][i])][RANK(s->c[c][i])];
}
/* Is there a place for every loose card if one card of rank p and one of rank q (0: none) must be uncovered and `keep` floors stay free? */
static int fits(const Rel *s, int l[4][14], int p, int q, int keep) {
    int A[15] = {0}, cap[15] = {0}, floors = -keep;
    for (int u = 0; u < 4; ++u) for (int r = 1; r <= 13; ++r) A[r] += l[u][r];
    for (int r = 1; r <= 13; ++r) cap[r] = A[r];
    for (int c = 0; c < 10; ++c) {
        int last = -1; floors += bare(s, c);
        for (int i = 0; i < s->n[c]; ++i) { if (s->kind[c][i] == DEALT) ++cap[RANK(s->c[c][i])]; else last = i; }
        if (last >= 0) ++cap[RANK(s->c[c][last])];
    }
    if (p) --cap[p];
    if (q) --cap[q];
    if ((p && cap[p] < 0) || (q && cap[q] < 0)) return 0;  /* no such card */
    int need = A[13];
    for (int r = 1; r < 13; ++r) if (A[r] > cap[r + 1]) need += A[r] - cap[r + 1];
    return need <= floors;
}
/* First-event test: every column still has a layout card. Collect all cards that might ever move before a column is cleared or a run finished. 1: neither can happen. */
static int frozen(const Rel *s) {
    Rel f = *s; int l[4][14], any[15] = {0};
    for (int c = 0; c < 10; ++c) if (bare(s, c)) return 0;
    if (s->done[0] + s->done[1] + s->done[2] + s->done[3] == 8) return 0;
    loose(s, l); for (int u = 0; u < 4; ++u) for (int r = 1; r <= 13; ++r) if (l[u][r] > 0) any[r] = 1;
    for (;;) {
        for (int again = 1; again;) {
            again = 0;
            for (int c = 0; c < 10; ++c) {
                int tops[15]; memcpy(tops, any, sizeof tops); for (int d = 0; d < 10; ++d) if (d != c && f.n[d]) tops[RANK(f.c[d][f.n[d] - 1])] = 1;
                for (int i = f.n[c] - 1; i >= 0; --i) {
                    int x = f.c[c][i], r = RANK(x);
                    if (i < f.n[c] - 1) { int y = f.c[c][i + 1], ok = SUIT(y) == SUIT(x) && RANK(y) < r;
                        if (f.kind[c][i + 1] != DEALT) ok = ok && RANK(y) == r - 1 && f.kind[c][i] == UP; else for (int g = RANK(y) + 1; ok && g < r; ++g) ok = l[SUIT(x)][g] > 0;
                        if (!ok) break; }
                    if (r == 13) { int ok = 1; for (int g = 1; g < RANK(f.c[c][f.n[c] - 1]); ++g) ok = ok && l[SUIT(x)][g] > 0; if (ok) return 0; break; }
                    if (tops[r + 1]) { for (int j = i; j < f.n[c]; ++j) { l[SUIT(f.c[c][j])][RANK(f.c[c][j])] = 1; any[RANK(f.c[c][j])] = 1; } f.n[c] = (uint8_t)i; again = 1; break; }
                }
                if (!f.n[c]) return 0;
            }
        }
        if (!f.rows) return 1;
        for (int c = 0; c < 10; ++c) { f.c[c][f.n[c]] = deck[104 - 10 * f.rows + c]; f.kind[c][f.n[c]++] = DEALT; }
        --f.rows;
    }
}
static int judge(const Rel *s, long *budget);
static int tryNext(const Rel *t, long *budget, int *sure) { int r = judge(t, budget); if (r == UNSURE) *sure = 0; return r == OPEN; }
/* Can the relaxed game be won from s? */
static int judge(const Rel *s, long *budget) {
    if (!s->rows && s->done[0] + s->done[1] + s->done[2] + s->done[3] == 8) return OPEN;
    uint8_t key[700]; int nk = relkey(s, key); uint8_t *e = tfind(&memo, key, nk, 0, NULL); if (e) return e[0];
    if (--*budget < 0) return UNSURE;
    int sure = 1, open = 0;
    if (!frozen(s)) {
        int l[4][14]; loose(s, l); Rel t;
        for (int c = 0; c < 10 && !open; ++c) {          /* fixed cards leave column c from the top; z is the lowest of them */
            int m[4][14]; memcpy(m, l, sizeof m); t = *s; int first = 0, prev = 0, prevKind = -1, suit = 0;
            while (t.n[c] && !open) {
                int i = t.n[c] - 1, z = t.c[c][i], kind = t.kind[c][i], r = RANK(z);
                if (prev) {
                    if (SUIT(z) != suit || r <= prev) break;
                    if (prevKind != DEALT) { if (r != prev + 1 || kind != UP) break; }      /* two layout cards: neighbours, and the lower one was face up already */
                    else { int ok = 1; for (int g = prev + 1; g < r; ++g) ok = ok && m[suit][g] > 0; if (!ok) break; }
                } else first = r, suit = SUIT(z);
                t.n[c] = (uint8_t)i; ++m[suit][r]; prev = r; prevKind = kind;
                if (i && t.kind[c][i - 1] == DOWN) t.kind[c][i - 1] = UP;                    /* turned up */
                int clear = !i && kind != DEALT;                                             /* z lay on the floor */
                /* what can lie directly under z */
                int under[15] = {0}; if (!clear) { if (kind == DEALT) for (int u = 0; u < 4; ++u) for (int g = 1; g <= 13; ++g) if (m[u][g] > 0) under[g] = 1; if (i) under[RANK(t.c[c][i - 1])] = 1; }
                /* the unit z..x moves: afterwards some x lies uncovered at its end, and so does what was under z */
                int legal = 0;
                for (int x = first; x >= 1 && !legal; --x) { if (x < first && m[suit][x] <= 0) break; if (clear) legal = fits(&t, m, x, 0, 1); else for (int g = 1; g <= 13 && !legal; ++g) if (under[g]) legal = fits(&t, m, x, g, 0); }
                if (legal && tryNext(&t, budget, &sure)) open = 1;
                /* or a run is finished here: its king is z, or a loose king on the floor of this column */
                if (!open && (r == 13 || (!i && kind == DEALT))) {
                    int ok = 1; for (int g = 1; g <= 13; ++g) ok = ok && m[suit][g] > 0;
                    if (ok) { for (int g = 1; g <= 13; ++g) --m[suit][g]; Rel w = t; ++w.done[suit]; int can = 0;
                        if (r != 13 || clear) can = fits(&w, m, 0, 0, 1); else { for (int g = 1; g <= 13 && !can; ++g) if (under[g]) can = fits(&w, m, g, 0, 0); }
                        if (can && tryNext(&w, budget, &sure)) open = 1;
                        for (int g = 1; g <= 13; ++g) ++m[suit][g]; }
                }
                if (r == 13) break;
            }
        }
        for (int u = 0; u < 4 && !open; ++u) {            /* a run of loose cards only */
            int ok = 1; for (int g = 1; g <= 13; ++g) ok = ok && l[u][g] > 0;
            if (!ok) continue;
            t = *s; ++t.done[u]; for (int g = 1; g <= 13; ++g) --l[u][g]; if (fits(&t, l, 0, 0, 1) && tryNext(&t, budget, &sure)) open = 1; for (int g = 1; g <= 13; ++g) ++l[u][g];
        }
        if (!open && s->rows) {                           /* stock row: no column may be empty, so a loose card for every floor */
            int n = 0, floors = 0; for (int u = 0; u < 4; ++u) for (int g = 1; g <= 13; ++g) n += l[u][g]; for (int c = 0; c < 10; ++c) floors += bare(s, c);
            if (n >= floors) { t = *s; for (int c = 0; c < 10; ++c) { t.c[c][t.n[c]] = deck[104 - 10 * t.rows + c]; t.kind[c][t.n[c]++] = DEALT; } --t.rows; if (tryNext(&t, budget, &sure)) open = 1; }
        }
    }
    int r = open ? OPEN : sure ? LOST : UNSURE;
    if (r != UNSURE) { e = tfind(&memo, key, nk, 1, NULL); if (!e) { tclear(&memo); e = tfind(&memo, key, nk, 1, NULL); } e[0] = (uint8_t)r; }
    return r;
}
static int rule(const Pos *p) {
    Rel s; memset(&s, 0, sizeof s); s.rows = p->rows; memcpy(s.done, p->done, 4);
    for (int c = 0; c < 10; ++c) { if (p->n[c] > 50) return UNSURE; s.n[c] = p->n[c]; for (int i = 0; i < p->n[c]; ++i) { s.c[c][i] = p->c[c][i]; s.kind[c][i] = i < p->down[c] ? DOWN : UP; } }
    long b = budget0; int r = judge(&s, &b); ++tests; lostTests += r == LOST; unsure += r == UNSURE; return r;
}
static int stillPos(const Pos *p) { Rel s; memset(&s, 0, sizeof s); s.rows = p->rows; memcpy(s.done, p->done, 4); for (int c = 0; c < 10; ++c) { if (p->n[c] > 50) return 0; s.n[c] = p->n[c]; for (int i = 0; i < p->n[c]; ++i) { s.c[c][i] = p->c[c][i]; s.kind[c][i] = i < p->down[c] ? DOWN : UP; } } return frozen(&s); }

/* ---- the real game ---- */
static void tidy(Pos *p, int c) {                        /* finished run leaves, then the last card is turned up */
    int n = p->n[c];
    if (n >= 13 && n - 13 >= p->down[c]) { int ok = 1, u = SUIT(p->c[c][n - 1]); for (int k = 0; k < 13; ++k) ok = ok && p->c[c][n - 1 - k] == (u << 4 | (k + 1)); if (ok) { p->n[c] = (uint8_t)(n - 13); ++p->done[u]; } }
    if (p->n[c] && p->down[c] == p->n[c]) --p->down[c];
}
static int won(const Pos *p) { return p->done[0] + p->done[1] + p->done[2] + p->done[3] == 8; }
static int canDeal(const Pos *p) { if (!p->rows) return 0; for (int c = 0; c < 10; ++c) if (!p->n[c]) return 0; return 1; }
static void deal(Pos *p) { for (int c = 0; c < 10; ++c) p->c[c][p->n[c]++] = deck[104 - 10 * p->rows + c]; --p->rows; for (int c = 0; c < 10; ++c) tidy(p, c); }
static int legal(const Pos *p, int f, int t, int k) {
    if (f == t || k < 1 || k > p->n[f] - p->down[f]) return 0;
    const uint8_t *x = p->c[f] + p->n[f] - k; for (int i = 1; i < k; ++i) if (x[i] != x[i - 1] - 1) return 0;   /* same suit, one lower: the codes differ by one */
    return !p->n[t] || RANK(p->c[t][p->n[t] - 1]) == RANK(x[0]) + 1;
}
static void move(Pos *p, int f, int t, int k) { memcpy(p->c[t] + p->n[t], p->c[f] + p->n[f] - k, (size_t)k); p->n[t] = (uint8_t)(p->n[t] + k); p->n[f] = (uint8_t)(p->n[f] - k); tidy(p, f); tidy(p, t); }
static int poskey(const Pos *p, uint8_t *k) {
    uint8_t part[10][130]; memset(part, 0, sizeof part); for (int c = 0; c < 10; ++c) { part[c][0] = p->n[c]; part[c][1] = p->down[c]; memcpy(part[c] + 2, p->c[c], p->n[c]); }
    if (!p->rows) qsort(part, 10, 130, part_cmp);
    int n = 0; k[n++] = p->rows; for (int u = 0; u < 4; ++u) k[n++] = p->done[u]; for (int c = 0; c < 10; ++c) { memcpy(k + n, part[c], (size_t)part[c][0] + 2); n += part[c][0] + 2; } return n;
}
static void unkey(const uint8_t *k, Pos *p) { memset(p, 0, sizeof *p); p->rows = *k++; for (int u = 0; u < 4; ++u) p->done[u] = *k++; for (int c = 0; c < 10; ++c) { p->n[c] = *k++; p->down[c] = *k++; memcpy(p->c[c], k, p->n[c]); k += p->n[c]; } }

typedef struct { uint8_t *mem; size_t top, cap; long n; } List;       /* keys with a two-byte length */
static void put(List *l, const uint8_t *k, int n) { if (l->top + (size_t)n + 2 > l->cap) { l->cap = l->cap ? l->cap * 2 : 1 << 20; l->mem = realloc(l->mem, l->cap); if (!l->mem) { puts("out of memory"); exit(3); } } l->mem[l->top] = (uint8_t)n; l->mem[l->top + 1] = (uint8_t)(n >> 8); memcpy(l->mem + l->top + 2, k, (size_t)n); l->top += (size_t)n + 2; ++l->n; }
static Table seen[6]; static int fail;
/* Walks the stage of all positions in `todo` (which grows) and hands every start of the next stage that is not proven lost to `out`. */
static void walk(List *todo, List *out, int stage) {
    Table *t = &seen[stage]; uint8_t k[700]; int fresh; tclear(t);
    for (size_t a = 0; a < todo->top;) { int n = todo->mem[a] | todo->mem[a + 1] << 8; if (!tfind(t, todo->mem + a + 2, n, 1, &fresh)) { puts("REJECTED: stage too large"); exit(1); } a += (size_t)n + 2; }
    for (size_t a = 0; a < todo->top && !fail;) {
        int n = todo->mem[a] | todo->mem[a + 1] << 8; Pos p, q; unkey(todo->mem + a + 2, &p); a += (size_t)n + 2; ++walked;
        if (won(&p)) { puts("REJECTED: a win exists"); fail = 1; return; }
        if (stillPos(&p)) continue;
        if (!p.rows && rule(&p) == LOST) continue;
        if (canDeal(&p)) { q = p; deal(&q); if (won(&q)) { puts("REJECTED: a win exists"); fail = 1; return; } if (!stillPos(&q) && !(stage + 1 >= from && rule(&q) == LOST)) { int m = poskey(&q, k); if (!tfind(&seen[5 - q.rows == 5 ? 5 : stage + 1], k, m, 0, NULL)) put(out, k, m); } }
        for (int f = 0; f < 10; ++f) for (int to = 0; to < 10; ++to) for (int c = 1; c <= p.n[f] - p.down[f]; ++c) if (legal(&p, f, to, c)) { q = p; move(&q, f, to, c); int m = poskey(&q, k); if (!tfind(t, k, m, 1, &fresh)) { puts("REJECTED: stage too large"); exit(1); } if (fresh) put(todo, k, m); }
    }
}
static int bycontent(const void *a, const void *b) { const uint8_t *x = *(uint8_t *const *)a, *y = *(uint8_t *const *)b; int n = x[0] | x[1] << 8, m = y[0] | y[1] << 8, d = memcmp(x + 2, y + 2, (size_t)(n < m ? n : m)); return d ? d : n - m; }
static void unique(List *l) {
    uint8_t **v = malloc((size_t)(l->n + 1) * sizeof *v); long n = 0; for (size_t a = 0; a < l->top; a += (size_t)(l->mem[a] | l->mem[a + 1] << 8) + 2) v[n++] = l->mem + a;
    qsort(v, (size_t)n, sizeof *v, bycontent); List o = {0}; for (long i = 0; i < n; ++i) if (!i || bycontent(&v[i - 1], &v[i])) put(&o, v[i] + 2, v[i][0] | v[i][1] << 8); free(v); free(l->mem); *l = o;
}
/* Everything that follows from one start: depth first, one start at a time. */
static void follow(const uint8_t *k, int n, int stage) {
    List in = {0}, out = {0}; put(&in, k, n); walk(&in, &out, stage); free(in.mem); if (fail || stage == 5) { free(out.mem); return; }
    unique(&out); for (size_t a = 0; a < out.top && !fail;) { int m = out.mem[a] | out.mem[a + 1] << 8; follow(out.mem + a + 2, m, stage + 1); a += (size_t)m + 2; } free(out.mem);
}
static void start(Pos *p) { memset(p, 0, sizeof *p); p->rows = 5; for (int i = 0; i < 54; ++i) p->c[i % 10][p->n[i % 10]++] = deck[i]; for (int c = 0; c < 10; ++c) p->down[c] = (uint8_t)(p->n[c] - 1); }
static int readDeck(const char *s) {
    int seenCard[64] = {0}; if (strlen(s) != 208) return 0;
    for (int i = 0; i < 104; ++i) { const char *r = strchr("A23456789TJQK", s[2 * i]), *u = strchr("CDHS", s[2 * i + 1]); if (!r || !u || !*r || !*u) return 0; deck[i] = (uint8_t)((u - "CDHS") << 4 | (r - "A23456789TJQK" + 1)); }
    for (int i = 0; i < 104; ++i) if (++seenCard[deck[i]] > 2) return 0;
    return 1;
}
int main(int argc, char **argv) {
    const char *d = NULL; char *after = NULL; int part = 0, parts = 1, lines = 0; size_t mega = 16;
    for (int i = 1; i < argc; ++i) { if (!strcmp(argv[i], "-r")) lines = 1; else if (argv[i][0] == '-' && i + 1 < argc) { char o = argv[i][1]; const char *v = argv[++i]; if (o == 'f') from = atoi(v); else if (o == 'a') after = argv[i]; else if (o == 'b') budget0 = atol(v); else if (o == 'm') mega = (size_t)atol(v); else if (o == 'p' && sscanf(v, "%d/%d", &part, &parts) == 2) {} else return 2; } else d = argv[i]; }
    size_t cap = 1; while (cap < mega * 2000000) cap *= 2;
    tinit(&memo, cap, mega * 60000000);
    if (lines) {
        static char buf[20000]; long n = 0, bad = 0, count = 0;
        while (fgets(buf, sizeof buf, stdin)) {
            char *w = strtok(buf, " \t\n"); if (!w || !readDeck(w)) { puts("bad deck"); return 1; } tclear(&memo); Pos p; start(&p); ++count;
            for (;;) { if (won(&p)) break; if (rule(&p) == LOST || stillPos(&p)) { ++bad; printf("WRONG: line %ld, position %ld called lost\n", count, n); } ++n; w = strtok(NULL, " \t\n"); if (!w) break; if (*w == 'D') { if (!canDeal(&p)) { puts("illegal deal"); return 1; } deal(&p); } else { const char *h = "0123456789abcdef"; int f = w[0] - '0', t = w[1] - '0', k = (int)(strchr(h, w[2]) - h); if (!legal(&p, f, t, k)) { puts("illegal move"); return 1; } move(&p, f, t, k); } }
            if (!won(&p)) { puts("line does not win"); return 1; }
        }
        printf("%ld winning lines, %ld positions, %ld over the budget, %ld called lost\n", count, n, unsure, bad); return bad != 0;
    }
    if (!d || !readDeck(d)) { puts("usage: winless DECK [-f FROM] [-b BUDGET] [-p I/N] [-m MILLIONS]"); return 2; }
    for (int i = 0; i < 6; ++i) tinit(&seen[i], (size_t)1 << 22, (size_t)300 << 20);
    if (after) {
        Pos p; uint8_t k[700]; start(&p);
        for (char *w = strtok(after, " ,"); w; w = strtok(NULL, " ,")) {
            if (*w == 'D') { if (!canDeal(&p)) { puts("illegal move"); return 2; } deal(&p); continue; }
            int c = w[2] >= 'a' ? w[2] - 'a' + 10 : w[2] - '0'; if (strlen(w) != 3 || w[0] < '0' || w[0] > '9' || w[1] < '0' || w[1] > '9' || !legal(&p, w[0] - '0', w[1] - '0', c)) { puts("illegal move"); return 2; }
            move(&p, w[0] - '0', w[1] - '0', c);
        }
        int byRule = rule(&p) == LOST; if (!byRule) follow(k, poskey(&p, k), 5 - p.rows); if (fail) return 1;
        printf("ACCEPTED: this position cannot be won (%s). Positions walked %ld, rule applied %ld, lost %ld, over the budget %ld\n", byRule ? "by the rule alone" : "all play listed", walked, tests, lostTests, unsure); return 0;
    }
    Pos p; uint8_t k[700]; start(&p); List a = {0}, b = {0}; put(&a, k, poskey(&p, k));
    for (int s = 0; s < 2 && !fail; ++s) { walk(&a, &b, s); free(a.mem); unique(&b); a = b; memset(&b, 0, sizeof b); }
    long j = 0; for (size_t x = 0; x < a.top && !fail; ++j) { int m = a.mem[x] | a.mem[x + 1] << 8; if (j % parts == part) follow(a.mem + x + 2, m, 2); x += (size_t)m + 2; }
    if (fail) return 1;
    printf("ACCEPTED%s: the deal cannot be won. Starts after the second row %ld, positions walked %ld, rule applied %ld, lost %ld, over the budget %ld, table emptied %zu times\n", parts > 1 ? " (this part only)" : "", a.n, walked, tests, lostTests, unsure, memo.clears);
    return 0;
}
