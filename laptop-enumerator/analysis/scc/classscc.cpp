// classscc DECK CHECKPOINTDIR MINSPACE MAXSPACE COUNT : split the WHOLE index space of a class into connected components of
// its class-preserving moves, and account for every index the enumeration does not reach.
#include "../bitcore.h"
#include <dirent.h>
#include <map>
#include <random>
#include <zstd.h>
typedef unsigned long long ull;
template <class F> static void successors(const State &p, F f) {   // f(successor, isDeal)
    State q; auto copy = [&]() { q.stage = p.stage; memcpy(q.removed, p.removed, 4); memcpy(q.n, p.n, 10); memcpy(q.down, p.down, 10); for (int i = 0; i < 10; i++) memcpy(q.c[i], p.c[i], p.n[i]); };
    bool empty = false; for (int i = 0; i < 10; i++) if (!p.n[i]) empty = true;
    if (p.stage < 5 && !empty) { copy(); q.stage++; for (int i = 0; i < 10; i++) q.c[i][q.n[i]++] = stockRow[p.stage][i]; for (int i = 0; i < 10; i++) settle(q, i); f(q, true); }
    for (int a = 0; a < 10; a++) for (int len = 1; len <= p.n[a] - p.down[a]; len++) {
        const int h = p.c[a][p.n[a] - len];
        if (len > 1 && (rankOf(h) == 0 || p.c[a][p.n[a] - len + 1] != h - 1)) break;
        for (int t = 0; t < 10; t++) {
            if (t == a || (p.n[t] && rankOf(p.c[t][p.n[t] - 1]) != rankOf(h) + 1)) continue;
            copy(); memcpy(q.c[t] + q.n[t], q.c[a] + q.n[a] - len, len); q.n[t] += len; q.n[a] -= len; settle(q, a); settle(q, t); f(q, false);
        }
    }
}
static bool holdsRun(const State &p) {   // a finished run still lying at the end of a column: not a possible position
    for (int i = 0; i < 10; i++) { if (p.n[i] - p.down[i] < 13 || rankOf(p.c[i][p.n[i] - 1]) != 0) continue; int j = 1; while (j < 13 && p.c[i][p.n[i] - 1 - j] == p.c[i][p.n[i] - 1] + j) j++; if (j == 13) return true; }
    return false;
}
int main(int argc, char **argv) {
    loadDeck(argv[1]); closureOnly = true;
    const std::string dir = argv[2]; const u64 lo = atoll(argv[3]), hi = atoll(argv[4]); int want = atoi(argv[5]);
    std::vector<std::string> names; DIR *d = opendir(dir.c_str()); while (dirent *e = readdir(d)) if (!strncmp(e->d_name, "s_", 2)) names.push_back(e->d_name); closedir(d); std::sort(names.begin(), names.end());
    std::map<std::string, std::pair<u64, std::vector<u64>>> found;   // record -> (space, union of its waiting pieces)
    for (auto &name : names) {
        FILE *f = fopen((dir + "/" + name).c_str(), "rb"); std::string s; char buf[1 << 16]; size_t n; while ((n = fread(buf, 1, sizeof buf, f))) s.append(buf, n); fclose(f);
        uint32_t ncls; memcpy(&ncls, &s[9], 4); size_t at = 13; std::vector<u64> w(512);
        for (uint32_t i = 0; i < ncls; i++) {
            uint32_t len; memcpy(&len, &s[at], 4); at += 4; const std::string rec = s.substr(at, len); at += len; u64 space, pos, pages; memcpy(&space, &s[at], 8); memcpy(&pos, &s[at + 8], 8); memcpy(&pages, &s[at + 16], 8); at += 24;
            for (u64 p = 0; p < pages; p++) { u64 idx; uint32_t z; memcpy(&idx, &s[at], 8); memcpy(&z, &s[at + 8], 4); at += 12;
                if (space >= lo && space <= hi) { auto &e = found[rec]; e.first = space; ZSTD_decompress(w.data(), 4096, &s[at], z); for (int k = 0; k < 512; k++) for (u64 v = w[k]; v; v &= v - 1) e.second.push_back(idx * 32768 + k * 64 + __builtin_ctzll(v)); }
                at += z; }
        }
    }
    std::vector<std::pair<u64, std::string>> by; for (auto &kv : found) if (kv.second.second.size() >= 1000) by.push_back({kv.second.first, kv.first});
    std::sort(by.begin(), by.end()); printf("%zu distinct classes in range; measuring %d spread by size\n", by.size(), want);
    for (int j = 0; j < want && !by.empty(); j++) {
            const std::string rec = by[(size_t)j * (by.size() - 1) / std::max(1, want - 1)].second; const u64 space = found[rec].first;
            std::vector<u64> seeds = found[rec].second; std::sort(seeds.begin(), seeds.end()); seeds.erase(std::unique(seeds.begin(), seeds.end()), seeds.end());
            State q0; unpack((const u8 *)rec.data(), q0); uint16_t br[128]; const int nb = breaks(q0, br); const u64 key = keyOf(q0); const std::string ck = classKey(q0);
            Codec codec(q0);
            std::vector<uint32_t> par(space); std::vector<uint8_t> kind(space, 0);   // 0 valid, 1 other index of a position, 2 holds a finished run
            auto find = [&](uint32_t x) { while (par[x] != x) { par[x] = par[par[x]]; x = par[x]; } return x; };
            for (u64 i = 0; i < space; i++) par[i] = i;
            State p; u64 edges = 0, checkedReverse = 0;
            std::vector<uint8_t> exits(space, 0);
            for (u64 i = 0; i < space; i++) {
                codec.unrank(i, q0.down, q0.removed, p);
                if (codec.rank(p) != i) { kind[i] = 1; continue; }
                if (holdsRun(p)) { kind[i] = 2; continue; }
                if (i % 101 == 0 && classKey(p) != ck) FATAL(12, "an index gives a position of another class");
                successors(p, [&](const State &s, bool deal) {
                    uint16_t b[128];
                    if (deal || keyOf(s) != key || breaks(s, b) != nb) { exits[i] = 1; return; }
                    const u64 j = codec.rank(s); edges++;
                    if (i % 97 == 0) { bool back = false; State cp = s; successors(cp, [&](const State &r, bool d) { if (!d && keyOf(r) == key && breaks(r, b) == nb && codec.rank(r) == i) back = true; }); checkedReverse++; if (!back) FATAL(12, "COUNTEREXAMPLE: a class-preserving move with no reverse"); }
                    uint32_t x = find(i), y = find(j); if (x != y) par[std::max(x, y)] = std::min(x, y);
                });
            }
            u64 h = 1469598103934665603ULL; for (u64 i = 0; i < space; i++) h = (h ^ (kind[i] ? 0xffffffffULL : find(i))) * 1099511628211ULL;
            { std::string shape; for (const auto &sl : codec.slot) shape += std::to_string(sl.anchor) + (sl.loose ? "l" : "") + "/" + std::to_string(q0.down[sl.column]) + " "; std::map<int, int> mv; for (int c = 0; c < 10; c++) for (int j = frozenTop(q0, c); j < q0.n[c]; j++) mv[q0.c[c][j]]++; shape += "|"; for (auto &kv : mv) shape += " " + std::to_string(kv.first) + "x" + std::to_string(kv.second); std::string fr; for (const auto &sl : codec.slot) { for (char x : sl.frozen) fr += std::to_string((u8)x) + "."; fr += " "; } printf("SHAPE %016llx partition %016llx frozen %s\n", (ull)std::hash<std::string>{}(shape), (ull)h, fr.c_str()); }
            std::vector<uint32_t> size(space, 0); std::vector<uint8_t> seeded(space, 0), leaves(space, 0);
            for (u64 i = 0; i < space; i++) if (!kind[i]) { const uint32_t r = find(i); size[r]++; leaves[r] |= exits[i]; }
            for (u64 s : seeds) { if (kind[s]) FATAL(12, "a reached position is marked impossible"); seeded[find(s)] = 1; }
            u64 n1 = 0, n2 = 0, comps = 0, hit = 0, reached = 0, single = 0, largest = 0, largestHit = 0, noexit = 0;
            for (u64 i = 0; i < space; i++) { n1 += kind[i] == 1; n2 += kind[i] == 2; if (!size[i]) continue; comps++; single += size[i] == 1; largest = std::max<u64>(largest, size[i]);
                if (seeded[i]) { hit++; reached += size[i]; largestHit = std::max<u64>(largestHit, size[i]); noexit += !leaves[i]; } }
            std::unique_ptr<Class> c(new Class); c->codec.reset(new Codec(q0)); memcpy(c->down, q0.down, 10); memcpy(c->removed, q0.removed, 4); c->key = key; c->nbreaks = nb; c->seen.init(space); c->todo.init(space);
            for (u64 s : seeds) if (c->seen.set(s)) { c->todo.set(s); c->pending++; }
            const u64 before = T.states; close(*c, 1, false); const u64 closure = T.states - before;
            if (closure != reached) FATAL(12, "closure %llu differs from the reached components %llu", (ull)closure, (ull)reached);
            printf("class %d: %d breaks, space %llu\n  impossible indices: %llu second names of a position, %llu with a finished run\n  positions in the class %llu in %llu components (%llu of one position, largest %llu)\n  reached %llu positions = %llu components (largest %llu), %zu entry positions; reached components with no exit %llu\n  unreached positions %llu in %llu components; moves checked for a reverse %llu of %llu: all have one\n",
                   j, nb, (ull)space, (ull)n1, (ull)n2, (ull)(space - n1 - n2), (ull)comps, (ull)single, (ull)largest, (ull)reached, (ull)hit, (ull)largestHit, seeds.size(), (ull)noexit, (ull)(space - n1 - n2 - reached), (ull)(comps - hit), (ull)checkedReverse, (ull)edges); fflush(stdout);
    }
}
