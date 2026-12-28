// enum: exact exhaustive enumeration of one four-suit Spider deal. No pruning, no heuristics, full-byte state equality.
//
//   enum DECK(208 chars) WORKDIR [threads] [max_set_GiB]
//
// Rules: deck cards 0..53 go to columns i%10 (last of each column face up), then five stock rows of ten. A move takes a suited
// descending run of face-up cards onto a card one rank higher (any suit) or onto an empty column. A row may be dealt only if no
// column is empty. A suited K..A at the end of a column leaves at once; then an exposed face-down card turns up. Eight runs = win.
//
// Only reduction: with the stock used up, columns that have no face-down card are interchangeable and are stored sorted.
//
// Layers. A layer = (stock rows dealt, face-down count of each column, runs removed per suit). Face-down counts only fall and
// removed runs never return, so rank = 200*stage + cards turned up + runs strictly rises whenever the layer changes. Ranks are
// processed in increasing order; each is finished for good, so every distinct state is counted and expanded exactly once.
// A "break" is a face-up card directly under a face-up card that is not exactly one rank below it. Moves only ever put a card
// on a card one rank higher or on an empty column, so while the layer stays the same the multiset of breaks (as card pairs) can
// only lose members. A class = (layer, frozen lower part of every column); it fixes the multiset of breaks. Within a rank of layers, classes with more breaks come first, so
// every edge leaving a class goes to a strictly later rank. This is checked on every generated move.
//
// Classes of one rank are spread over BUCKETS files; a whole class is always in one bucket. A bucket is loaded into an exact
// hash set, closed under the moves that stay in the class, and everything leaving the class is appended to a later file.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <mutex>
#include <set>
#include <string>
#include <sys/resource.h>
#include <sys/stat.h>
#include <cerrno>
#include <thread>
#include <unistd.h>
#include <unordered_map>
#include <vector>

typedef uint8_t u8;
typedef uint64_t u64;
static const int BUCKETS = 512, SHARDS = 1024, CHUNK = 1 << 16, MAXREC = 6 + (6 * 114 + 7) / 8;
static u8 orig[10][6], origDown[10], stockRow[5][10];   // card = 1 + suit*13 + rank0 (1..52)
static std::string work;

struct State { u8 stage, removed[4], n[10], down[10], c[10][105]; };

static inline int rankOf(int x) { return (x - 1) % 13; }   // 0 = ace, 12 = king
static inline int suitOf(int x) { return (x - 1) / 13; }
static u64 hashRec(const u8 *p, int len);

static u64 keyOf(const State &s) {
    u64 k = s.stage;
    for (int i = 0; i < 10; i++) k = k << 3 | s.down[i];
    for (int i = 0; i < 4; i++) k = k << 2 | s.removed[i];   // two decks: 0..2
    return k;
}
static void keyParts(u64 k, int &stage, int down[10], int rem[4]) {
    for (int i = 3; i >= 0; i--) { rem[i] = k & 3; k >>= 2; }
    for (int i = 9; i >= 0; i--) { down[i] = k & 7; k >>= 3; }
    stage = (int)k;
}
static int faceUp(int stage, const int down[10], const int rem[4]) {
    int m = 54 + 10 * stage;
    for (int i = 0; i < 10; i++) m -= down[i];
    for (int i = 0; i < 4; i++) m -= 13 * rem[i];
    return m;
}
static int recLen(const u8 *rec) {
    u64 k = 0; memcpy(&k, rec, 6);
    int st, d[10], r[4]; keyParts(k, st, d, r);
    return 6 + (6 * (faceUp(st, d, r) + 10) + 7) / 8;
}
// sorted list of breaks as (lower<<6 | upper); returns the count
static int breaks(const State &s, uint16_t *out) {
    int m = 0;
    for (int i = 0; i < 10; i++)
        for (int j = s.down[i] + 1; j < s.n[i]; j++)
            if (rankOf(s.c[i][j - 1]) != rankOf(s.c[i][j]) + 1) out[m++] = (uint16_t)(s.c[i][j - 1] << 6 | s.c[i][j]);
    std::sort(out, out + m);
    return m;
}
// Frozen part of a column: everything up to the upper card of its topmost break (in a column with face-down cards and no
// break, the lowest face-up card). No move inside a class can touch it. In stage 5 columns without face-down cards may be in any
// order, so their hashes are added; all other columns are hashed with their position.
static u64 classHash(const State &s, u64 key) {
    u64 h = key * 0x9E3779B97F4A7C15ULL, loose = 0;
    for (int i = 0; i < 10; i++) {
        int top = s.down[i] ? s.down[i] + 1 : 0;   // number of frozen cards
        for (int j = s.n[i] - 1; j > s.down[i]; j--)
            if (rankOf(s.c[i][j - 1]) != rankOf(s.c[i][j]) + 1) { top = j + 1; break; }
        if (!top) continue;
        const bool interchangeable = s.stage == 5 && !s.down[i];
        u64 x = hashRec(s.c[i] + s.down[i], top - s.down[i]) + (interchangeable ? 0 : (u64)(i + 1) * 0xD6E8FEB86659FD93ULL);
        x *= 0xBF58476D1CE4E5B9ULL; x ^= x >> 31;
        if (interchangeable) loose += x; else h = (h ^ x) * 0x94D049BB133111EBULL;
    }
    h = (h ^ loose) * 0xBF58476D1CE4E5B9ULL;
    return h ^ h >> 32;
}
static int rankNumber(const State &s, int nb) {
    int v = 200 * s.stage;
    for (int i = 0; i < 10; i++) v += origDown[i] - s.down[i];
    for (int i = 0; i < 4; i++) v += s.removed[i];
    return v * 128 + (127 - nb);
}

// record = 6 bytes layer key, then for each column its face-up cards as 6-bit codes followed by code 0
static int pack(const State &s, u8 *out) {
    int order[10];
    for (int i = 0; i < 10; i++) order[i] = i;
    if (s.stage == 5) {
        int free_[10], nf = 0;
        for (int i = 0; i < 10; i++) if (!s.down[i]) free_[nf++] = i;
        int sorted[10]; memcpy(sorted, free_, sizeof(int) * nf);
        std::sort(sorted, sorted + nf, [&](int a, int b) {
            int m = std::min(s.n[a], s.n[b]);
            int c = memcmp(s.c[a], s.c[b], m);
            return c ? c < 0 : s.n[a] < s.n[b];
        });
        for (int j = 0; j < nf; j++) order[free_[j]] = sorted[j];
    }
    u64 k = keyOf(s); memcpy(out, &k, 6);
    u8 *p = out + 6; unsigned acc = 0; int bits = 0;
    auto put = [&](unsigned v) { acc |= v << bits; bits += 6; while (bits >= 8) { *p++ = (u8)acc; acc >>= 8; bits -= 8; } };
    for (int i = 0; i < 10; i++) {
        int c = order[i];
        for (int j = s.down[c]; j < s.n[c]; j++) put(s.c[c][j]);
        put(0);
    }
    if (bits) *p++ = (u8)acc;
    return (int)(p - out);
}
static void unpack(const u8 *rec, State &s) {
    u64 k = 0; memcpy(&k, rec, 6);
    int st, d[10], r[4]; keyParts(k, st, d, r);
    s.stage = st;
    for (int i = 0; i < 4; i++) s.removed[i] = r[i];
    const u8 *p = rec + 6; unsigned acc = 0; int bits = 0;
    auto get = [&]() { while (bits < 6) { acc |= (unsigned)*p++ << bits; bits += 8; } unsigned v = acc & 63; acc >>= 6; bits -= 6; return v; };
    for (int i = 0; i < 10; i++) {
        s.down[i] = d[i]; int n = 0;
        for (; n < d[i]; n++) s.c[i][n] = orig[i][n];
        for (unsigned v; (v = get());) { if (v > 52 || n >= 104) { fprintf(stderr, "MALFORMED RECORD\n"); _exit(6); } s.c[i][n++] = v; }
        s.n[i] = n;
    }
}

// take off a finished run, then turn up a card
static void settle(State &s, int c) {
    if (s.n[c] - s.down[c] >= 13) {
        int last = s.c[c][s.n[c] - 1];
        if (rankOf(last) == 0) {
            int j = 1;
            while (j < 13 && s.c[c][s.n[c] - 1 - j] == last + j) j++;
            if (j == 13) { s.n[c] -= 13; s.removed[suitOf(last)]++; }
        }
    }
    if (s.n[c] && s.n[c] == s.down[c]) s.down[c]--;
}

static u64 hashRec(const u8 *p, int len) {
    u64 h = 0x9E3779B97F4A7C15ULL ^ (u64)len, w;
    while (len >= 8) { memcpy(&w, p, 8); h = (h ^ w) * 0xBF58476D1CE4E5B9ULL; h ^= h >> 29; p += 8; len -= 8; }
    if (len) { w = 0; memcpy(&w, p, len); h = (h ^ w) * 0x94D049BB133111EBULL; }
    h ^= h >> 31; h *= 0xD6E8FEB86659FD93ULL; h ^= h >> 32;
    return h;
}

static std::atomic<u64> setBytes{0};
#define FATAL(code, ...) do { fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); _exit(code); } while (0)
static u64 maxBytes;

struct Shard {
    std::mutex m;
    std::vector<u8 *> chunk; std::vector<int> used;
    std::vector<u64> slot;   // tag(24) | chunk*CHUNK+offset+1 (40)
    size_t n = 0, curChunk = 0; int curOff = 0; u64 bytes = 0; std::atomic<u64> *pending = nullptr;
    void reset() {
        for (u8 *c : chunk) free(c);
        setBytes -= bytes; bytes = 0;
        chunk.clear(); used.clear(); std::vector<u64>().swap(slot); n = 0; curChunk = 0; curOff = 0;
    }
    static void *must(void *p) { if (!p) { fprintf(stderr, "OUT OF MEMORY\n"); _exit(3); } return p; }
    void grow() {
        size_t ns = slot.empty() ? 64 : slot.size() * 2;
        std::vector<u64> t(ns, 0);
        setBytes += (ns - slot.size()) * 8; bytes += (ns - slot.size()) * 8;
        for (u64 e : slot) if (e) {
            u64 ref = (e & ((1ULL << 40) - 1)) - 1;
            const u8 *r = chunk[ref / CHUNK] + ref % CHUNK;
            size_t j = hashRec(r, recLen(r)) & (ns - 1);
            while (t[j]) j = (j + 1) & (ns - 1);
            t[j] = e;
        }
        slot.swap(t);
    }
    void add(const u8 *rec, int len, u64 h) {
        std::lock_guard<std::mutex> g(m);
        if ((n + 1) * 10 > slot.size() * 7) grow();
        u64 tag = h >> 40;
        size_t j = h & (slot.size() - 1);
        for (; slot[j]; j = (j + 1) & (slot.size() - 1)) {
            if (slot[j] >> 40 != tag) continue;
            u64 ref = (slot[j] & ((1ULL << 40) - 1)) - 1;
            const u8 *r = chunk[ref / CHUNK] + ref % CHUNK;
            // the first 6 bytes (layer key) fix the length, so equal prefixes imply equal lengths
            if (!memcmp(r, rec, 6) && !memcmp(r, rec, len)) return;
        }
        if (chunk.empty() || used.back() + len > CHUNK) {
            chunk.push_back((u8 *)must(malloc(CHUNK))); used.push_back(0);
            bytes += CHUNK;
            if ((setBytes += CHUNK) > maxBytes) { fprintf(stderr, "SET LIMIT EXCEEDED\n"); _exit(4); }
        }
        u64 ref = (u64)(chunk.size() - 1) * CHUNK + used.back();
        memcpy(chunk.back() + used.back(), rec, len); used.back() += len;
        slot[j] = tag << 40 | (ref + 1);
        n++;
        (*pending)++;
    }
    int take(u8 *buf, int cap) {   // copy out records not yet expanded
        std::lock_guard<std::mutex> g(m);
        int got = 0, at = 0;
        while (curChunk < chunk.size() && got < 128) {
            if (curOff >= used[curChunk]) { if (curChunk + 1 >= chunk.size()) break; curChunk++; curOff = 0; continue; }
            const u8 *r = chunk[curChunk] + curOff; int len = recLen(r);
            if (at + len > cap) break;
            memcpy(buf + at, r, len); at += len; curOff += len; got++;
        }
        return got;
    }
};
// the states of one bucket; small buckets get few shards and one thread each, so many run at once
struct Table {
    std::vector<Shard> shards; std::atomic<u64> pending{0};
    explicit Table(int ns) : shards(ns) { for (auto &x : shards) x.pending = &pending; }
    void insert(const u8 *rec, int len) {
        u64 h = hashRec(rec, len);
        shards[(h >> 24) & (shards.size() - 1)].add(rec, len, h);
    }
    u64 count() { u64 n = 0; for (auto &x : shards) { std::lock_guard<std::mutex> g(x.m); n += x.n; } return n; }
    void reset() { for (auto &x : shards) x.reset(); }
};

static std::mutex fileLock[BUCKETS], todoLock;
static std::set<int> todo;   // rank*BUCKETS+bucket of files waiting
static std::string fileName(int rank, int b) { return work + "/r" + std::to_string(rank) + "_" + std::to_string(b); }
static void appendFile(const std::string &name, const std::vector<u8> &v) {
    FILE *f = fopen(name.c_str(), "ab");
    if (!f || fwrite(v.data(), 1, v.size(), f) != v.size() || fclose(f)) { fprintf(stderr, "WRITE FAILED %s\n", name.c_str()); _exit(5); }
}

struct Stats { u64 states = 0, moves = 0, deals = 0, wins = 0, withEmpty = 0, maxRuns = 0, emitted = 0; u64 perStage[6] = {0}; u64 loaded = 0; };

struct Worker {
    std::unordered_map<int, std::vector<u8>> out;   // rank*BUCKETS+bucket -> records
    std::vector<u8> dealLog[6];
    std::vector<u8> cache;                          // exact cache of recent out-of-layer records: skips certain repeats only
    static const int CSLOTS = 1 << 17;
    Stats st;
    Table *tab = nullptr;
    Worker() : cache((size_t)CSLOTS * (MAXREC + 1), 0) {}
    void flushOne(int id, std::vector<u8> &v) {
        if (v.empty()) return;
        std::lock_guard<std::mutex> g(fileLock[id % BUCKETS]);
        appendFile(fileName(id / BUCKETS, id % BUCKETS), v); v.clear();
        std::lock_guard<std::mutex> t(todoLock); todo.insert(id);
    }
    void flushDeals(int s) {
        static std::mutex m;
        if (dealLog[s].empty()) return;
        std::lock_guard<std::mutex> g(m);
        appendFile(work + "/deal" + std::to_string(s), dealLog[s]); dealLog[s].clear();
    }
    void flushAll() {
        for (auto &kv : out) flushOne(kv.first, kv.second);
        out.clear();
        for (int s = 0; s < 6; s++) flushDeals(s);
    }
    // route a successor: same layer -> set; later layer -> file of its rank
    void emit(const State &q, u64 parentKey, const uint16_t *pbr, int pnb, u64 pclass, int prank, bool isDeal) {
        u8 rec[MAXREC + 8];
        int len = pack(q, rec);
        u64 k = keyOf(q);
        uint16_t br[128];
        int nb = breaks(q, br);
        if (k == parentKey) {
            if (!std::includes(pbr, pbr + pnb, br, br + nb)) { fprintf(stderr, "INTERNAL: a move created a break\n"); _exit(8); }
            if (nb == pnb) {
                if (classHash(q, k) != pclass) { fprintf(stderr, "INTERNAL: a frozen prefix changed\n"); _exit(8); }
                tab->insert(rec, len); return;
            }
        }
        if (rankNumber(q, nb) <= prank) FATAL(8, "INTERNAL: successor not after parent");
        u64 h = hashRec(rec, len);
        u8 *slot = &cache[(size_t)(h & (CSLOTS - 1)) * (MAXREC + 1)];
        if (slot[0] == len && !memcmp(slot + 1, rec, len)) return;
        slot[0] = (u8)len; memcpy(slot + 1, rec, len);
        int rank = rankNumber(q, nb);
        if (rank <= prank) FATAL(8, "INTERNAL: successor rank %d not after parent rank %d", rank, prank);
        int b = (int)(classHash(q, k) % BUCKETS);
        std::vector<u8> &v = out[rank * BUCKETS + b];
        v.insert(v.end(), rec, rec + len); st.emitted++;
        if (v.size() > (1 << 17)) flushOne(rank * BUCKETS + b, v);
        if (isDeal) { dealLog[q.stage].insert(dealLog[q.stage].end(), rec, rec + len); if (dealLog[q.stage].size() > (1 << 17)) flushDeals(q.stage); }
    }
    void expand(const u8 *rec) {
        State p; unpack(rec, p);
        u64 k = 0; memcpy(&k, rec, 6);
        st.states++; st.perStage[p.stage]++;
        int runs = p.removed[0] + p.removed[1] + p.removed[2] + p.removed[3];
        if ((u64)runs > st.maxRuns) st.maxRuns = runs;
        if (runs == 8) st.wins++;
        bool empty = false;
        for (int i = 0; i < 10; i++) if (!p.n[i]) empty = true;
        if (empty) st.withEmpty++;
        uint16_t pbr[128];
        int pnb = breaks(p, pbr);
        const u64 pclass = classHash(p, k);
        const int prank = rankNumber(p, pnb);
        State q;
        auto copy = [&]() {
            q.stage = p.stage; memcpy(q.removed, p.removed, 4); memcpy(q.n, p.n, 10); memcpy(q.down, p.down, 10);
            for (int i = 0; i < 10; i++) memcpy(q.c[i], p.c[i], p.n[i]);
        };
        if (p.stage < 5 && !empty) {
            copy(); q.stage++;
            for (int i = 0; i < 10; i++) q.c[i][q.n[i]++] = stockRow[p.stage][i];
            for (int i = 0; i < 10; i++) settle(q, i);
            st.deals++; emit(q, k, pbr, pnb, pclass, prank, true);
        }
        for (int f = 0; f < 10; f++) {
            for (int len = 1; len <= p.n[f] - p.down[f]; len++) {
                int head = p.c[f][p.n[f] - len];
                if (len > 1 && (rankOf(head) == 0 || p.c[f][p.n[f] - len + 1] != head - 1)) break;
                for (int t = 0; t < 10; t++) {
                    if (t == f) continue;
                    if (p.n[t] && rankOf(p.c[t][p.n[t] - 1]) != rankOf(head) + 1) continue;
                    copy();
                    memcpy(q.c[t] + q.n[t], q.c[f] + q.n[f] - len, len);
                    q.n[t] += len; q.n[f] -= len;
                    settle(q, f); settle(q, t);
                    st.moves++; emit(q, k, pbr, pnb, pclass, prank, false);
                }
            }
        }
    }
};

static size_t loadFile(const std::string &name, int threads, Table &tab) {   // insert every whole record; a cut-off tail stops the run
    FILE *f = fopen(name.c_str(), "rb");
    if (!f) FATAL(5, "OPEN FAILED %s: %s", name.c_str(), strerror(errno));
    struct stat sb; std::vector<u8> buf(stat(name.c_str(), &sb) || sb.st_size >= (1 << 24) ? (1 << 24) : (size_t)sb.st_size + MAXREC);
    size_t have = 0, total = 0;
    for (;;) {
        size_t got = fread(buf.data() + have, 1, buf.size() - have, f);
        have += got;
        std::vector<size_t> at; size_t pos = 0;
        while (pos + 6 <= have) { int len = recLen(&buf[pos]); if (pos + len > have) break; at.push_back(pos); pos += len; }
        int nt = at.size() < 2000 ? 1 : threads;
        auto put = [&](int i) { for (size_t j = i; j < at.size(); j += nt) tab.insert(&buf[at[j]], recLen(&buf[at[j]])); };
        std::vector<std::thread> th;
        for (int i = 1; i < nt; i++) th.emplace_back(put, i);
        put(0);
        for (auto &t : th) t.join();
        total += at.size();
        memmove(buf.data(), buf.data() + pos, have - pos); have -= pos;
        if (!got) break;
    }
    if (ferror(f)) FATAL(5, "READ FAILED %s", name.c_str());
    fclose(f);
    if (have) { fprintf(stderr, "TRUNCATED RECORD in %s: delete the work directory and restart\n", name.c_str()); exit(6); }
    return total;
}

int main(int argc, char **argv) {
    if (argc < 3 || strlen(argv[1]) != 208) { fprintf(stderr, "usage: enum DECK WORKDIR [threads] [max_GiB]\n"); return 2; }
    const char *deck = argv[1]; work = argv[2];
    int threads = argc > 3 ? atoi(argv[3]) : 8;
    maxBytes = (u64)((argc > 4 ? atof(argv[4]) : 20.0) * (1ULL << 30));
    int cnt[53] = {0}; u8 card[104];
    for (int i = 0; i < 104; i++) {
        const char *r = strchr("A23456789TJQK", deck[2 * i]), *s = strchr("CDHS", deck[2 * i + 1]);
        if (!r || !s) return 2;
        card[i] = 1 + (int)(s - "CDHS") * 13 + (int)(r - "A23456789TJQK");
        cnt[card[i]]++;
    }
    for (int x = 1; x <= 52; x++) if (cnt[x] != 2) { fprintf(stderr, "not two decks\n"); return 2; }
    State init; memset(&init, 0, sizeof init);
    for (int i = 0; i < 54; i++) init.c[i % 10][init.n[i % 10]++] = card[i];
    for (int i = 0; i < 10; i++) { init.down[i] = origDown[i] = init.n[i] - 1; memcpy(orig[i], init.c[i], init.n[i]); }
    for (int i = 54; i < 104; i++) stockRow[(i - 54) / 10][(i - 54) % 10] = card[i];

    mkdir(work.c_str(), 0755);
    std::string manifest = work + "/manifest";
    std::unordered_map<int, int> done;
    Stats total;
    u64 biggestEver = 0;
    if (FILE *f = fopen(manifest.c_str(), "r")) {
        unsigned long long v[14]; int r, b; char line[512];
        while (fgets(line, sizeof line, f)) {
            if (!strchr(line, '\n') || sscanf(line, "%d %d %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu", &r, &b, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8, v + 9, v + 10, v + 11, v + 12, v + 13) != 16) FATAL(9, "DAMAGED MANIFEST");
            if (done.count(r * BUCKETS + b)) FATAL(9, "PARTITION RECORDED TWICE %d %d", r, b);
            total.loaded += v[13]; biggestEver = std::max<u64>(biggestEver, v[0]);
            done[r * BUCKETS + b] = 1;
            total.states += v[0]; total.moves += v[1]; total.deals += v[2]; total.wins += v[3]; total.withEmpty += v[4];
            total.maxRuns = std::max<u64>(total.maxRuns, v[5]); total.emitted += v[6];
            for (int s = 0; s < 6; s++) total.perStage[s] += v[7 + s];
        }
        fclose(f);
    } else {
        u8 rec[MAXREC + 8]; int len = pack(init, rec);
        uint16_t br[128]; int nb = breaks(init, br);
        std::vector<u8> v(rec, rec + len);
        appendFile(fileName(rankNumber(init, nb), (int)(classHash(init, keyOf(init)) % BUCKETS)), v);
    }
    if (DIR *dir = opendir(work.c_str())) {
        while (dirent *e = readdir(dir)) { int r, b; if (sscanf(e->d_name, "r%d_%d", &r, &b) == 2) todo.insert(r * BUCKETS + b); }
        closedir(dir);
    }
    // A process killed during an append leaves part of a record at the end of a file. It belongs to the bucket that was running,
    // which is redone, so cut it off now, before anything is appended behind it.
    for (int id : todo) {
        const std::string name = fileName(id / BUCKETS, id % BUCKETS);
        FILE *f = fopen(name.c_str(), "rb"); if (!f) FATAL(5, "OPEN FAILED %s", name.c_str());
        static std::vector<u8> buf(1 << 24); size_t have = 0; u64 good = 0;
        for (;;) {
            const size_t got = fread(buf.data() + have, 1, buf.size() - have, f); have += got;
            size_t pos = 0;
            while (pos + 6 <= have) { const int len = recLen(&buf[pos]); if (pos + len > have) break; pos += len; }
            good += pos; memmove(buf.data(), buf.data() + pos, have - pos); have -= pos;
            if (!got) break;
        }
        if (ferror(f)) FATAL(5, "READ FAILED %s", name.c_str());
        fclose(f);
        if (have) { printf("cut off an incomplete record of %zu bytes in %s\n", have, name.c_str()); if (truncate(name.c_str(), (off_t)good)) FATAL(5, "TRUNCATE FAILED %s", name.c_str()); }
    }
    int sessions = 0;
    { FILE *f = fopen((work + "/sessions").c_str(), "a+"); if (!f) FATAL(5, "cannot write sessions"); fputs("s\n", f); rewind(f); for (int c; (c = fgetc(f)) != EOF;) sessions += c == '\n'; fclose(f); }
    std::vector<Worker> workers(threads);
    auto t0 = std::chrono::steady_clock::now(), lastPrint = t0;
    u64 peakSet = 0, biggestBucket = 0;
    std::mutex book;   // manifest, totals, progress
    const off_t BIG = 4 << 20;   // seed files from this size are expanded by all threads together

    // expand everything in the table; run by one thread or by several
    auto drain = [&](Worker &w, Table &tab, int i, int nt, int rank, int b) {
        std::vector<u8> buf(128 * MAXREC);
        const int ns = (int)tab.shards.size();
        int s = i * (ns / nt) % ns, misses = 0;
        auto last = std::chrono::steady_clock::now();
        while (tab.pending.load()) {
            int got = tab.shards[s].take(buf.data(), (int)buf.size());
            if (!got) {
                s = (s + 1) % ns;
                if (++misses > ns) { if (nt > 1) std::this_thread::sleep_for(std::chrono::microseconds(100)); misses = 0; }
                continue;
            }
            misses = 0;
            const u8 *r = buf.data();
            for (int j = 0; j < got; j++) { w.expand(r); r += recLen(r); }
            tab.pending -= got;
            s = (s + 1) % ns;
            if (i == 0 && std::chrono::steady_clock::now() - last > std::chrono::seconds(30)) {
                last = std::chrono::steady_clock::now();
                printf("  ... rank %d bucket %d: %llu states in set, %llu pending, %.2f GiB\n", rank, b, (unsigned long long)tab.count(), (unsigned long long)tab.pending.load(), setBytes.load() / 1073741824.0);
                fflush(stdout);
            }
        }
    };
    // after a bucket is closed: flush everything it produced, then record it, then drop its file
    auto finish = [&](int id, Stats &d, u64 inSet, u64 loaded) {
        const int rank = id / BUCKETS, b = id % BUCKETS;
        std::lock_guard<std::mutex> g(book);
        total.loaded += loaded;
        if (d.states != inSet) { fprintf(stderr, "INTERNAL: expanded %llu of %llu\n", (unsigned long long)d.states, (unsigned long long)inSet); _exit(7); }
        biggestBucket = std::max(biggestBucket, inSet);
        FILE *m = fopen(manifest.c_str(), "a");
        fprintf(m, "%d %d %llu %llu %llu %llu %llu %llu %llu", rank, b, (unsigned long long)d.states, (unsigned long long)d.moves, (unsigned long long)d.deals, (unsigned long long)d.wins, (unsigned long long)d.withEmpty, (unsigned long long)d.maxRuns, (unsigned long long)d.emitted);
        for (int s = 0; s < 6; s++) fprintf(m, " %llu", (unsigned long long)d.perStage[s]);
        fprintf(m, " %llu\n", (unsigned long long)loaded); if (fclose(m)) { fprintf(stderr, "WRITE FAILED manifest\n"); _exit(5); }
        remove(fileName(rank, b).c_str());
        total.states += d.states; total.moves += d.moves; total.deals += d.deals; total.wins += d.wins; total.withEmpty += d.withEmpty;
        total.emitted += d.emitted; total.maxRuns = std::max(total.maxRuns, d.maxRuns);
        for (int s = 0; s < 6; s++) total.perStage[s] += d.perStage[s];
        auto now = std::chrono::steady_clock::now();
        if (now - lastPrint > std::chrono::seconds(20)) {
            lastPrint = now;
            printf("t=%.0fs rank %d bucket %d: total states %llu, wins %llu, stage5 %llu, max runs %llu\n", std::chrono::duration<double>(now - t0).count(), rank, b,
                   (unsigned long long)total.states, (unsigned long long)total.wins, (unsigned long long)total.perStage[5], (unsigned long long)total.maxRuns);
            fflush(stdout);
        }
    };
    auto delta = [](const Stats &a, const Stats &z, Stats &d) {
        d.states += a.states - z.states; d.moves += a.moves - z.moves; d.deals += a.deals - z.deals; d.wins += a.wins - z.wins;
        d.withEmpty += a.withEmpty - z.withEmpty; d.emitted += a.emitted - z.emitted; d.maxRuns = std::max(d.maxRuns, a.maxRuns);
        for (int s = 0; s < 6; s++) d.perStage[s] += a.perStage[s] - z.perStage[s];
    };

    Table big(SHARDS);
    while (!todo.empty()) {
        // all waiting buckets of the lowest rank; they cannot add to one another
        const int rank = *todo.begin() / BUCKETS;
        std::vector<int> small, large;
        while (!todo.empty() && *todo.begin() / BUCKETS == rank) {
            const int id = *todo.begin(); todo.erase(todo.begin());
            std::string name = fileName(rank, id % BUCKETS);
            if (done.count(id)) { remove(name.c_str()); continue; }
            struct stat sb;
            if (stat(name.c_str(), &sb)) FATAL(9, "MISSING PARTITION %s", name.c_str());
            (sb.st_size >= BIG ? large : small).push_back(id);
        }
        if (!small.empty()) {
            std::atomic<size_t> next{0};
            auto run = [&](int i) {
                Worker &w = workers[i];
                Table tab(16);
                for (size_t j; (j = next++) < small.size();) {
                    const int id = small[j];
                    w.tab = &tab;
                    const u64 loaded = loadFile(fileName(rank, id % BUCKETS), 1, tab);
                    const Stats before = w.st;
                    drain(w, tab, 0, 1, rank, id % BUCKETS);
                    w.flushAll();
                    Stats d; delta(w.st, before, d);
                    finish(id, d, tab.count(), loaded);
                    tab.reset();
                }
            };
            std::vector<std::thread> th;
            for (int i = 1; i < std::min<int>(threads, (int)small.size()); i++) th.emplace_back(run, i);
            run(0);
            for (auto &t : th) t.join();
        }
        for (int id : large) {
            const int b = id % BUCKETS;
            const u64 loaded = loadFile(fileName(rank, b), threads, big);
            std::vector<Stats> before;
            for (auto &w : workers) { before.push_back(w.st); w.tab = &big; }
            std::vector<std::thread> th;
            for (int i = 0; i < threads; i++) th.emplace_back([&, i]() { drain(workers[i], big, i, threads, rank, b); });
            for (auto &t : th) t.join();
            peakSet = std::max<u64>(peakSet, setBytes.load());
            Stats d;
            for (int i = 0; i < threads; i++) { workers[i].flushAll(); delta(workers[i].st, before[i], d); }
            finish(id, d, big.count(), loaded);
            big.reset();
        }
    }
    printf("DONE\nunique states %llu\n", (unsigned long long)total.states);
    for (int s = 0; s < 6; s++) printf("  stage %d: %llu\n", s, (unsigned long long)total.perStage[s]);
    printf("moves generated %llu\ndeals generated %llu\nstates with an empty column %llu\nmax completed runs %llu\nwinning states %llu\n",
           (unsigned long long)total.moves, (unsigned long long)total.deals, (unsigned long long)total.withEmpty, (unsigned long long)total.maxRuns, (unsigned long long)total.wins);
    printf("peak set (large buckets) %.2f GiB, largest bucket %llu states (this session), %.0f s\n", peakSet / 1073741824.0, (unsigned long long)biggestBucket,
           std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    printf("VERDICT: %s\n", total.wins ? "WINNABLE" : "NO WINNING LINE (exhaustive)");
    {   // audit: nothing may be left unprocessed, and in one session every record written must have been read
        DIR *dir = opendir(work.c_str());
        if (!dir) FATAL(9, "cannot audit work directory");
        while (dirent *e = readdir(dir)) { int r, bb; if (sscanf(e->d_name, "r%d_%d", &r, &bb) == 2) FATAL(9, "UNPROCESSED PARTITION %s", e->d_name); }
        closedir(dir);
        if (sessions == 1 && total.loaded != total.emitted + 1) FATAL(9, "RECORD BALANCE: written %llu + 1, read %llu", (unsigned long long)total.emitted, (unsigned long long)total.loaded);
        rusage ru; getrusage(RUSAGE_SELF, &ru);
        const u64 gen = total.moves + total.deals;
        printf("successors generated %llu\nrepeat arrivals removed %llu\nrecords written to disk %llu\nrecords read from disk %llu\n",
               (unsigned long long)gen, (unsigned long long)(gen + 1 - total.states), (unsigned long long)total.emitted, (unsigned long long)total.loaded);
        printf("largest bucket, all sessions %llu\nsessions %d\npeak RSS this session %ld kB\n", (unsigned long long)std::max(biggestEver, biggestBucket), sessions, ru.ru_maxrss);
        FILE *c = fopen((work + "/COMPLETE").c_str(), "w");
        if (!c || fprintf(c, "unique %llu\nwins %llu\n", (unsigned long long)total.states, (unsigned long long)total.wins) < 0 || fclose(c)) FATAL(5, "cannot write COMPLETE");
        printf("COMPLETE unique=%llu wins=%llu\n", (unsigned long long)total.states, (unsigned long long)total.wins);
    }
    return 0;
}
