// spiderbm2: as spiderbm, with adaptive compressed bit pages (pagestore.h). Same checkpoint format, ledger and audit.
// Limits (GiB, environment): SPBM_REACHED_GIB 6, SPBM_WAITING_GIB 2 (page caches), SPBM_SOURCE_GIB 8, SPBM_DEST_GIB 6, SPBM_MAX_GIB 20.
// spiderbm: exhaustive enumeration with one bit per class configuration and compressed, atomic checkpoints.
//
//   spiderbm init    DECK DIR                  new run from the deal
//   spiderbm convert DECK OLDDIR DIR           checkpoint from an unfinished record-based run (OLDDIR is only read)
//   spiderbm verify  DECK OLDDIR DIR           check that DIR holds exactly OLDDIR's pending positions
//   spiderbm run     DECK DIR THREADS SECONDS  explore; exit 0 = complete, 20 = paused (time, disk, signal), else error
//
// DIR: s_<rank>_<batch>  immutable compressed bitmaps of positions waiting at that rank
//      ledger            append-only; a batch counts only once its block, ending "C <batch>", is on disk
// A batch processes some classes of the lowest waiting rank. All successors leaving a class have a higher rank, so inputs are
// never touched; they are deleted only after every class of their rank is committed. An uncommitted batch is simply redone.
#include "codec.h"
#include "pagestore.h"
#include <condition_variable>
#include <csignal>
#include <dirent.h>
#include <set>
#include <sys/statvfs.h>
#include <zlib.h>
#include <zstd.h>

#ifdef INDEXED_SUPPORT
#ifdef TEST
#error "Sampled and support builds must stay separate"
#endif
#include "spider/support.hpp"
static std::string identity;
static std::atomic<u64> tested{0}, rejected{0}, limited{0};
static bool pruneExit(const State &q) {
    spider::Card col[10][104], stock[50];
    const spider::Card *ptr[10];
    int length[10];
    auto card = [](int c) { return spider::makeCard(suitOf(c), rankOf(c) + 1); };
    for (int i = 0; i < 10; ++i) {
        ptr[i] = col[i];
        length[i] = q.n[i];
        for (int j = 0; j < length[i]; ++j) col[i][j] = card(q.c[i][j]);
    }
    const int rows = 5 - q.stage;
    for (int r = 0; r < rows; ++r)
        for (int i = 0; i < 10; ++i) stock[10*r+i] = card(stockRow[q.stage+r][i]);
    auto proof = spider::supportProof<10,13>(ptr,length,stock,rows,INDEXED_SUPPORT,q.down);
    ++tested;
    if (proof.limit) { ++limited; return false; }
    if (proof.lost) ++rejected;
    return proof.lost;
}
static const char *ledgerName = "/indexed-support.ledger";
#else
static const char *ledgerName = "/ledger";
#endif

using ps::PAGEBITS; using ps::WORDS; static const int PAGEBYTES = ps::BYTES;
static const u64 MIN_FREE = 5ULL << 30, FREE_MARGIN = 512ULL << 20;
static std::string dirPath;
static void crashPoint(const char *name) { const char *e = getenv("CRASH_AT"); if (e && !strcmp(e, name)) raise(SIGKILL); }

static ps::Pool reachedPool, waitingPool;   // reached and waiting sets have their own caches and budgets
static u64 gib(const char *name, double dflt) { const char *e = getenv(name); return (u64)((e ? atof(e) : dflt) * (1ULL << 30)); }
static u64 heldBytes() { return reachedPool.held() + waitingPool.held(); }

struct Class {
    std::unique_ptr<Codec> codec; std::string rec;   // rec: any position of the class, in packed form
    u8 down[10], removed[4]; u64 key = 0; int nbreaks = 0, rank = 0;
    ps::Set seen, todo; std::atomic<u64> pending{0}; std::once_flag once;
};
static void setup(Class &c, const State &q) {
    uint16_t br[128]; c.nbreaks = breaks(q, br); c.rank = rankNumber(q, c.nbreaks); c.key = keyOf(q);
    memcpy(c.down, q.down, 10); memcpy(c.removed, q.removed, 4);
    u8 rec[MAXREC + 8]; const int len = pack(q, rec); c.rec.assign((const char *)rec, len);
    c.codec.reset(new Codec(q)); c.seen.init(c.codec->space, &reachedPool);
}

// destination classes of the running batch, by rank and class key; sharded locks
struct Dest { std::mutex m; std::unordered_map<std::string, std::unique_ptr<Class>> map; };
static Dest dest[64];
static std::atomic<u64> destClasses{0};
static Class *destClass(const State &q) {
    const std::string k = classKey(q);
    Dest &d = dest[std::hash<std::string>()(k) % 64];
    Class *c;
    { std::lock_guard<std::mutex> g(d.m); auto &p = d.map[k]; if (!p) { p.reset(new Class); destClasses++; } c = p.get(); }
    std::call_once(c->once, [&] { setup(*c, q); });
    return c;
}

// ---------------------------------------------------------------------------------------------------------------- files
static void syncDir() { int fd = open(dirPath.c_str(), O_RDONLY); if (fd < 0 || fsync(fd)) FATAL(5, "cannot sync %s", dirPath.c_str()); close(fd); }
static u64 freeBytes() { struct statvfs v; if (statvfs(dirPath.c_str(), &v)) FATAL(5, "statvfs"); return (u64)v.f_bavail * v.f_frsize; }
static void put(std::string &o, const void *p, size_t n) { o.append((const char *)p, n); }
template <class T> static void putv(std::string &o, T v) { put(o, &v, sizeof v); }

// one segment: classes of one rank. Layout: "SPBM1", u32 rank, u32 classes, then per class
// u32 reclen, record, u64 space, u64 positions, u64 pages, then per page u64 index, u32 length, zstd data; u32 crc32 at the end
struct SegmentInfo { std::string name; int rank; u64 classes, positions; uint32_t crc; };
static SegmentInfo writeSegment(const std::string &name, int rank, const std::vector<Class *> &cls) {
    std::string o = "SPBM1";
    putv(o, (uint32_t)rank); putv(o, (uint32_t)cls.size());
    u64 positions = 0; std::vector<ps::u64> raw(WORDS); std::vector<char> comp(ZSTD_compressBound(PAGEBYTES));
    for (Class *c : cls) {
        std::string body; u64 npages = 0, n = 0;
        for (u64 p = 0; p < c->seen.pages; p++) if (c->seen.read(p, raw.data())) {
            for (int i = 0; i < WORDS; i++) n += __builtin_popcountll(raw[i]);
            const size_t z = ZSTD_compress(comp.data(), comp.size(), raw.data(), PAGEBYTES, 3);
            if (ZSTD_isError(z)) FATAL(5, "compression failed");
            putv(body, p); putv(body, (uint32_t)z); put(body, comp.data(), z); npages++;
        }
        putv(o, (uint32_t)c->rec.size()); o += c->rec; putv(o, c->codec->space); putv(o, n); putv(o, npages); o += body; positions += n;
    }
    const uint32_t crc = crc32(0, (const Bytef *)o.data(), o.size()); putv(o, crc);
    if (freeBytes() < MIN_FREE + o.size() + FREE_MARGIN) { printf("PAUSE: free disk would fall below the reserve\n"); exit(20); }
    const std::string path = dirPath + "/" + name, tmp = path + ".tmp";
    FILE *f = fopen(tmp.c_str(), "wb");
    if (!f || fwrite(o.data(), 1, o.size(), f) != o.size()) FATAL(5, "write failed %s", tmp.c_str());
    crashPoint("mid-segment");
    if (fflush(f) || fsync(fileno(f)) || fclose(f) || rename(tmp.c_str(), path.c_str())) FATAL(5, "cannot finish %s", path.c_str());
    return {name, rank, cls.size(), positions, crc};
}
static std::string readFile(const std::string &path) {
    FILE *f = fopen(path.c_str(), "rb"); if (!f) FATAL(9, "MISSING FILE %s", path.c_str());
    struct stat st; if (fstat(fileno(f), &st)) FATAL(5, "stat failed %s", path.c_str());
    std::string s((size_t)st.st_size, '\0');   // exact size up front: growing a buffer would need several times the file
    if (fread(&s[0], 1, s.size(), f) != s.size()) FATAL(5, "read failed %s", path.c_str());
    fclose(f); return s;
}
struct Section { int file; size_t at; u64 space, positions, npages; std::string rec; };
static std::string checkedSegment(const std::string &name, uint32_t expectCrc, int &rank, std::vector<Section> &out, int fileNo) {
    std::string s = readFile(dirPath + "/" + name);
    uint32_t crc, ncls, r;
    if (s.size() < 17 || s.compare(0, 5, "SPBM1")) FATAL(9, "BAD SEGMENT %s", name.c_str());
    memcpy(&crc, &s[s.size() - 4], 4);
    if (crc != crc32(0, (const Bytef *)s.data(), s.size() - 4) || crc != expectCrc) FATAL(9, "CHECKSUM MISMATCH %s", name.c_str());
    size_t at = 5; auto get = [&](void *p, size_t n) { if (at + n > s.size() - 4) FATAL(9, "SHORT SEGMENT %s", name.c_str()); memcpy(p, &s[at], n); at += n; };
    get(&r, 4); get(&ncls, 4); rank = r;
    for (uint32_t i = 0; i < ncls; i++) {
        Section x; x.file = fileNo; uint32_t len; get(&len, 4); x.rec.resize(len); get(&x.rec[0], len);
        get(&x.space, 8); get(&x.positions, 8); get(&x.npages, 8); x.at = at;
        for (u64 p = 0; p < x.npages; p++) { u64 idx; uint32_t z; get(&idx, 8); get(&z, 4); if (at + z > s.size() - 4) FATAL(9, "SHORT SEGMENT %s", name.c_str()); at += z; }
        out.push_back(x);
    }
    return s;
}
// OR a section into a class's bitmap
static void loadSection(const std::string &file, const Section &x, Class &c) {
    if (x.space != c.codec->space) FATAL(9, "SPACE MISMATCH: the numbering differs from the one that wrote the checkpoint");
    size_t at = x.at; std::vector<ps::u64> raw(WORDS); u64 total = 0;
    for (u64 p = 0; p < x.npages; p++) {
        u64 idx; uint32_t z; memcpy(&idx, &file[at], 8); memcpy(&z, &file[at + 8], 4); at += 12;
        if (idx >= c.seen.pages || ZSTD_decompress(raw.data(), PAGEBYTES, &file[at], z) != (size_t)PAGEBYTES) FATAL(9, "BAD PAGE");
        at += z;
        c.seen.orPage(idx, raw.data());
        for (int i = 0; i < WORDS; i++) total += __builtin_popcountll(raw[i]);
    }
    if (total != x.positions) FATAL(9, "POSITION COUNT MISMATCH");
}

// --------------------------------------------------------------------------------------------------------------- ledger
struct Tally { u64 states = 0, moves = 0, deals = 0, wins = 0, empty = 0;
    void add(const Tally &o) { states += o.states; moves += o.moves; deals += o.deals; wins += o.wins; empty += o.empty; } };
struct Ledger {
    Tally base, total; u64 batch = 0; bool done = false;
    std::map<std::string, SegmentInfo> waiting;        // produced, not yet consumed
    std::set<std::string> doneKeys;                    // "rank keyhex" of committed classes
};
static std::string hexKey(const std::string &s) { static const char *d = "0123456789abcdef"; std::string o; for (unsigned char c : s) { o += d[c >> 4]; o += d[c & 15]; } return o; }
static std::string sealed(const std::string &line) { char b[16]; snprintf(b, sizeof b, " %08lx\n", crc32(0, (const Bytef *)line.data(), line.size())); return line + b; }
static void commit(const std::string &block) {
    FILE *f = fopen((dirPath + ledgerName).c_str(), "ab");
    if (!f) FATAL(5, "cannot open ledger");
    const size_t half = block.size() / 2;
    if (fwrite(block.data(), 1, half, f) != half || fflush(f)) FATAL(5, "ledger write");
    crashPoint("mid-ledger");
    if (fwrite(block.data() + half, 1, block.size() - half, f) != block.size() - half || fflush(f) || fsync(fileno(f)) || fclose(f)) FATAL(5, "ledger write");
}
// replay the ledger, cut off anything after the last complete commit, and remove files that no commit refers to
static Ledger recover() {
    Ledger L; const std::string path = dirPath + ledgerName, s = readFile(path);
#ifdef INDEXED_SUPPORT
    if (s.find(sealed(identity)) != 0) FATAL(9, "wrong deck or support version");
#endif
    size_t at = 0, good = 0; std::vector<std::string> block;
    while (at < s.size()) {
        const size_t nl = s.find('\n', at); if (nl == std::string::npos) break;
        std::string line = s.substr(at, nl - at); at = nl + 1;
        const size_t sp = line.rfind(' ');
        if (sp == std::string::npos || sealed(line.substr(0, sp)) != line + "\n") break;
        block.push_back(line.substr(0, sp));
        if (block.back()[0] != 'C') continue;
        for (const std::string &l : block) {
            char name[64], key[512]; int rank; unsigned long long a, b, c, d, e, g, h; unsigned crc;
#ifdef INDEXED_SUPPORT
            if (l == identity) continue;
#endif
            if (l[0] == 'B') { if (sscanf(l.c_str(), "B %llu %llu %llu %llu %llu", &a, &b, &c, &d, &e) != 5) FATAL(9, "bad ledger"); L.base = {a, b, c, d, e}; }
            else if (l[0] == 'P') { if (sscanf(l.c_str(), "P %63s %d %llu %llu %x", name, &rank, &a, &b, &crc) != 5) FATAL(9, "bad ledger"); if (!L.waiting.emplace(name, SegmentInfo{name, rank, a, b, crc}).second) FATAL(9, "segment listed twice"); }
            else if (l[0] == 'K') { if (sscanf(l.c_str(), "K %d %511s %llu %llu %llu %llu %llu %llu %llu", &rank, key, &a, &b, &c, &d, &e, &g, &h) != 9) FATAL(9, "bad ledger"); if (!L.doneKeys.insert(std::to_string(rank) + " " + key).second) FATAL(9, "class committed twice"); L.total.add({c, d, e, h, g}); }
            else if (l[0] == 'X') { if (sscanf(l.c_str(), "X %63s", name) != 1 || !L.waiting.erase(name)) FATAL(9, "consumed an unknown segment"); }
            else if (l[0] == 'C') { if (sscanf(l.c_str(), "C %llu", &a) != 1 || a != L.batch) FATAL(9, "batch numbers not consecutive"); L.batch++; }
            else if (l[0] == 'D') L.done = true;
            else if (l[0] == 'N') {}
            else FATAL(9, "unknown ledger line");
        }
        block.clear(); good = at;
    }
    if (!good) FATAL(9, "ledger holds no commit");
    if (good < s.size()) { printf("recovery: dropped %zu bytes of an unfinished commit\n", s.size() - good); if (truncate(path.c_str(), good)) FATAL(5, "truncate"); }
    DIR *d = opendir(dirPath.c_str()); std::vector<std::string> junk; std::set<std::string> present;
    while (dirent *e = readdir(d)) if (!strncmp(e->d_name, "s_", 2)) { if (L.waiting.count(e->d_name)) present.insert(e->d_name); else junk.push_back(e->d_name); }
    closedir(d);
    for (auto &n : junk) if (remove((dirPath + "/" + n).c_str())) FATAL(5, "cannot remove %s", n.c_str());
    if (!junk.empty()) printf("recovery: removed %zu files of unfinished or finished work\n", junk.size());
    for (auto &kv : L.waiting) if (!present.count(kv.first)) FATAL(9, "MISSING SEGMENT %s", kv.first.c_str());
    syncDir();
    return L;
}

// ------------------------------------------------------------------------------------------------------------ expansion
#ifdef CHECK_REFERENCE
static void observe(const State &);
#endif
static void expand(Class &c, const State &p, Tally &st) {
    uint16_t pbr[128]; const int pnb = breaks(p, pbr);
    bool empty = false; for (int i = 0; i < 10; i++) if (!p.n[i]) empty = true;
    st.states++; if (empty) st.empty++;
    if (p.removed[0] + p.removed[1] + p.removed[2] + p.removed[3] == 8) st.wins++;
    State q;
    auto copy = [&]() {
        q.stage = p.stage; memcpy(q.removed, p.removed, 4); memcpy(q.n, p.n, 10); memcpy(q.down, p.down, 10);
        for (int i = 0; i < 10; i++) memcpy(q.c[i], p.c[i], p.n[i]);
    };
    auto emit = [&]() {
#ifdef CHECK_REFERENCE
        observe(q); return;
#endif
        uint16_t br[128]; const int nb = breaks(q, br);
        if (keyOf(q) == c.key && nb == pnb) {
            const u64 i = c.codec->rank(q);   // rank() stops the run if q is outside the class
            if (c.seen.set(i)) { c.todo.set(i); c.pending++; }
            return;
        }
        if (rankNumber(q, nb) <= c.rank) FATAL(8, "INTERNAL: successor not after parent");
#ifdef INDEXED_SUPPORT
        if (pruneExit(q)) return;
#endif
        Class *d = destClass(q);
        d->seen.set(d->codec->rank(q));
    };
    if (p.stage < 5 && !empty) {
        copy(); q.stage++;
        for (int i = 0; i < 10; i++) q.c[i][q.n[i]++] = stockRow[p.stage][i];
        for (int i = 0; i < 10; i++) settle(q, i);
        st.deals++;
#ifdef TEST
        static const u64 mod = strtoull(getenv("SAMPLE5"), 0, 10); u8 t[MAXREC + 8]; const int tl = pack(q, t);
        if (q.stage < 5 || hashRec(t, tl) % mod == 0)
#endif
        emit();
    }
    for (int f = 0; f < 10; f++)
        for (int len = 1; len <= p.n[f] - p.down[f]; len++) {
            const int head = p.c[f][p.n[f] - len];
            if (len > 1 && (rankOf(head) == 0 || p.c[f][p.n[f] - len + 1] != head - 1)) break;
            for (int t = 0; t < 10; t++) {
                if (t == f || (p.n[t] && rankOf(p.c[t][p.n[t] - 1]) != rankOf(head) + 1)) continue;
                copy();
                memcpy(q.c[t] + q.n[t], q.c[f] + q.n[f] - len, len); q.n[t] += len; q.n[f] -= len;
                settle(q, f); settle(q, t);
                st.moves++; emit();
            }
        }
}
// close a loaded class under the moves that stay inside it
static Tally closeClass(Class &c, int threads) {
    c.todo.init(c.codec->space, &waitingPool);
    u64 n = 0;
    { std::vector<ps::u64> w(WORDS); for (u64 p = 0; p < c.seen.pages; p++) if (c.seen.read(p, w.data())) { c.todo.orPage(p, w.data()); for (int i = 0; i < WORDS; i++) n += __builtin_popcountll(w[i]); } }
    c.pending = n;
    Tally sum; std::mutex m;
    auto last = std::chrono::steady_clock::now(); std::atomic<u64> expanded{0};
    while (c.pending.load()) {
        std::atomic<u64> next{0};
        auto run = [&] {
            Tally st; State p; std::vector<ps::u64> w(WORDS);
            const u64 hard = gib("SPBM_MAX_GIB", 20);
            for (u64 pg; (pg = next++) < c.todo.pages;) {
                if (!c.todo.take(pg, w.data())) continue;
                // nothing is lost by stopping here: only committed batches count
                if (heldBytes() > hard) { printf("PAUSE: bit pages exceed SPBM_MAX_GIB; batch not committed\n"); fflush(stdout); _exit(20); }
                for (int i = 0; i < WORDS; i++)
                    for (u64 bits = w[i]; bits; bits &= bits - 1) {
                        c.codec->unrank((pg << PAGEBITS) + (u64)i * 64 + __builtin_ctzll(bits), c.down, c.removed, p);
                        expand(c, p, st);
                        c.pending--;
                        if (!(++expanded & 0xfffff) && std::chrono::steady_clock::now() - last > std::chrono::seconds(120) && m.try_lock()) {
                            last = std::chrono::steady_clock::now();
                            printf("  inside a class of space %llu: %llu expanded, %llu waiting, pages held %.2f GiB\n", (unsigned long long)c.codec->space, (unsigned long long)expanded.load(), (unsigned long long)c.pending.load(), heldBytes() / 1073741824.0); fflush(stdout); m.unlock();
                        }
                    }
            }
            std::lock_guard<std::mutex> g(m); sum.add(st);
        };
        std::vector<std::thread> th; for (int i = 1; i < threads; i++) th.emplace_back(run);
        run(); for (auto &t : th) t.join();
    }
    if (sum.states != c.seen.count()) FATAL(7, "INTERNAL: expanded %llu of %llu", (unsigned long long)sum.states, (unsigned long long)c.seen.count());
    return sum;
}

// write the destination classes as segments and return their ledger lines
static std::string flushDest(u64 batch) {
    std::map<int, std::vector<Class *>> by;
    for (auto &d : dest) for (auto &kv : d.map) by[kv.second->rank].push_back(kv.second.get());
    std::string lines;
    for (auto &kv : by) {
        std::sort(kv.second.begin(), kv.second.end(), [](Class *a, Class *b) { return a->rec < b->rec; });
        const SegmentInfo s = writeSegment("s_" + std::to_string(kv.first) + "_" + std::to_string(batch), kv.first, kv.second);
        char l[256]; snprintf(l, sizeof l, "P %s %d %llu %llu %08x", s.name.c_str(), s.rank, (unsigned long long)s.classes, (unsigned long long)s.positions, s.crc);
        lines += sealed(l);
        for (Class *c : kv.second) { State q; unpack((const u8 *)c->rec.data(), q); lines += sealed("N " + std::to_string(kv.first) + " " + hexKey(classKey(q))); }
    }
    for (auto &d : dest) d.map.clear();
    destClasses = 0;
    syncDir();
    return lines;
}

static void readDeck(const char *deck) {
    if (strlen(deck) != 208) FATAL(2, "deck must be 208 characters");
    loadDeck(deck);
}
static void newDir(const Tally &base) {
    if (mkdir(dirPath.c_str(), 0755)) FATAL(2, "directory exists or cannot be made: %s", dirPath.c_str());
    char l[256]; snprintf(l, sizeof l, "B %llu %llu %llu %llu %llu", (unsigned long long)base.states, (unsigned long long)base.moves, (unsigned long long)base.deals, (unsigned long long)base.wins, (unsigned long long)base.empty);
    std::string first = sealed(l);
#ifdef INDEXED_SUPPORT
    first = sealed(identity) + first;
#endif
    const std::string lines = flushDest(0);
    commit(first + lines + sealed("C 0"));
    syncDir();
}
static std::map<int, std::vector<std::string>> oldFiles(const std::string &old) {
    std::map<int, std::vector<std::string>> ranks;
    // a file whose bucket the manifest already records was only awaiting deletion: its positions are counted, skip it
    std::set<std::pair<int, int>> finished;
    if (FILE *m = fopen((old + "/manifest").c_str(), "r")) { char line[512]; int r, b; while (fgets(line, sizeof line, m)) if (sscanf(line, "%d %d", &r, &b) == 2) finished.insert({r, b}); fclose(m); }
    DIR *d = opendir(old.c_str()); if (!d) FATAL(5, "cannot open %s", old.c_str());
    while (dirent *e = readdir(d)) { int r, b; if (sscanf(e->d_name, "r%d_%d", &r, &b) == 2) { if (finished.count({r, b})) printf("skipping finished bucket file %s\n", e->d_name); else ranks[r].push_back(old + "/" + e->d_name); } }
    closedir(d);
    for (auto &kv : ranks) std::sort(kv.second.begin(), kv.second.end());
    return ranks;
}
template <class F> static void parallel(size_t n, int threads, F f) {
    std::atomic<size_t> next{0};
    auto run = [&] { for (size_t j; (j = next++) < n;) f(j); };
    std::vector<std::thread> th; for (int i = 1; i < threads; i++) th.emplace_back(run);
    run(); for (auto &t : th) t.join();
}

static int convert(const std::string &old) {
    Tally base;
    FILE *m = fopen((old + "/manifest").c_str(), "r"); if (!m) FATAL(5, "no manifest in %s", old.c_str());
    char line[512];
    while (fgets(line, sizeof line, m)) {
        int r, b; unsigned long long v[5];
        if (!strchr(line, '\n') || sscanf(line, "%d %d %llu %llu %llu %llu %llu", &r, &b, v, v + 1, v + 2, v + 3, v + 4) != 7) FATAL(9, "damaged manifest");
        base.add({v[0], v[1], v[2], v[3], v[4]});
    }
    fclose(m);
    auto ranks = oldFiles(old);
    u64 records = 0;
    for (auto &kv : ranks) {
        std::atomic<u64> n{0};
        parallel(kv.second.size(), 16, [&](size_t j) {
            n += eachRecord(kv.second[j], [&](const u8 *r, int) {
                State s; unpack(r, s); Class *c = destClass(s);
                if (c->rank != kv.first) FATAL(9, "record of another rank");
                c->seen.set(c->codec->rank(s));
            });
        });
        records += n;
        printf("converted rank %d: %llu records\n", kv.first, (unsigned long long)n.load()); fflush(stdout);
    }
    newDir(base);
    printf("CONVERTED records %llu, states already finished %llu\n", (unsigned long long)records, (unsigned long long)base.states);
    return 0;
}

// independent of rank(): every set bit is turned back into a position and matched against the original records
static int verify(const std::string &old) {
    Ledger L = recover();
    if (L.batch != 1) FATAL(2, "verify needs a freshly converted checkpoint");
    auto ranks = oldFiles(old);
    u64 records = 0, distinct = 0, bits = 0, classes = 0; std::set<int> covered;
    for (auto &kv : L.waiting) {
        std::vector<Section> secs; int rank; const std::string data = checkedSegment(kv.first, kv.second.crc, rank, secs, 0);
        if (!ranks.count(rank)) FATAL(30, "VERIFY: segment rank %d has no original files", rank);
        covered.insert(rank);
        std::unordered_map<std::string, size_t> byKey;
        for (size_t i = 0; i < secs.size(); i++) { State s; unpack((const u8 *)secs[i].rec.data(), s); if (!byKey.emplace(classKey(s), i).second) FATAL(30, "VERIFY: class twice"); }
        std::vector<std::atomic<int>> used(secs.size());
        std::atomic<u64> nrec{0}, ndis{0}, nbit{0};
        const std::vector<std::string> &files = ranks[rank];
        // files in flight are limited by their combined size: each needs about twice its size in memory
        std::mutex room; std::condition_variable freed; u64 used_bytes = 0;
        parallel(files.size(), 8, [&](size_t j) {
            struct stat st; if (stat(files[j].c_str(), &st)) FATAL(5, "stat failed");
            struct Hold { std::mutex &m; std::condition_variable &cv; u64 &used; u64 n;
                Hold(std::mutex &m, std::condition_variable &cv, u64 &used, u64 n) : m(m), cv(cv), used(used), n(n) { std::unique_lock<std::mutex> g(m); cv.wait(g, [&] { return !used || used + n <= (4ULL << 30); }); used += n; }
                ~Hold() { std::lock_guard<std::mutex> g(m); used -= n; cv.notify_all(); } } hold(room, freed, used_bytes, (u64)st.st_size);
            const std::string buf = readFile(files[j]);
            std::vector<size_t> at; at.reserve(buf.size() / 40 + 16);
            for (size_t p = 0; p < buf.size();) { if (p + 6 > buf.size()) FATAL(30, "VERIFY: incomplete record"); const int len = recLen((const u8 *)&buf[p]); if (p + len > buf.size()) FATAL(30, "VERIFY: incomplete record"); at.push_back(p); p += len; }
            size_t cap = 16; while (cap < 2 * at.size() + 16) cap *= 2;
            std::vector<size_t> slot(cap, 0); std::vector<bool> marked(cap, false);
            auto find = [&](const u8 *r, int len) { size_t h = hashRec(r, len) & (cap - 1); while (slot[h] && memcmp(&buf[slot[h] - 1], r, len)) h = (h + 1) & (cap - 1); return h; };
            std::set<size_t> mine; u64 d = 0;
            for (size_t p : at) {
                const int len = recLen((const u8 *)&buf[p]); const size_t h = find((const u8 *)&buf[p], len);
                if (slot[h]) continue;
                slot[h] = p + 1; d++;
                State s; unpack((const u8 *)&buf[p], s); auto it = byKey.find(classKey(s));
                if (it == byKey.end()) FATAL(30, "VERIFY: a record's class is missing from the checkpoint");
                mine.insert(it->second);
            }
            u64 got = 0;
            for (size_t i : mine) {
                if (used[i]++) FATAL(30, "VERIFY: class present in two original files");
                Class c; State rep; unpack((const u8 *)secs[i].rec.data(), rep); setup(c, rep); loadSection(data, secs[i], c);
                State q; u8 out[MAXREC + 8];
                std::vector<ps::u64> w(WORDS);
                for (u64 p = 0; p < c.seen.pages; p++) if (c.seen.read(p, w.data()))
                    for (int k = 0; k < WORDS; k++) for (u64 v = w[k]; v; v &= v - 1) {
                        const u64 index = (p << PAGEBITS) + (u64)k * 64 + __builtin_ctzll(v);
                        if (index >= c.codec->space) FATAL(30, "VERIFY: bit outside the space");
                        c.codec->unrank(index, c.down, c.removed, q);
                        const int len = pack(q, out); const size_t h = find(out, len);
                        if (!slot[h]) FATAL(30, "VERIFY: checkpoint holds a position that was not pending");
                        if (marked[h]) FATAL(30, "VERIFY: two bits for one position");
                        marked[h] = true; got++;
                    }
            }
            if (got != d) FATAL(30, "VERIFY: %llu pending positions but %llu bits", (unsigned long long)d, (unsigned long long)got);
            nrec += at.size(); ndis += d; nbit += got;
        });
        for (auto &u : used) if (u != 1) FATAL(30, "VERIFY: checkpoint class with no original records");
        records += nrec; distinct += ndis; bits += nbit; classes += secs.size();
        printf("verified rank %d: %llu records, %llu distinct = %llu bits\n", rank, (unsigned long long)nrec.load(), (unsigned long long)ndis.load(), (unsigned long long)nbit.load()); fflush(stdout);
    }
    if (covered.size() != ranks.size()) FATAL(30, "VERIFY: original ranks missing from the checkpoint");
    rusage ru; getrusage(RUSAGE_SELF, &ru); printf("verify peak RSS %.2f GiB\n", ru.ru_maxrss / 1048576.0);
    printf("VERIFIED EQUIVALENT: records %llu, distinct positions %llu, bits %llu, classes %llu\n", (unsigned long long)records, (unsigned long long)distinct, (unsigned long long)bits, (unsigned long long)classes);
    return 0;
}

static volatile sig_atomic_t stopAsked = 0;
static int run(int threads, double seconds) {
    signal(SIGTERM, [](int) { stopAsked = 1; }); signal(SIGINT, [](int) { stopAsked = 1; });
    Ledger L = recover();
    const auto t0 = std::chrono::steady_clock::now(); auto lastPrint = t0;
    auto elapsed = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
    Tally session;
    reachedPool.budget = (long long)gib("SPBM_REACHED_GIB", 6); waitingPool.budget = (long long)gib("SPBM_WAITING_GIB", 2);
    const u64 LARGE = 1ULL << 22, SOURCE_BUDGET = gib("SPBM_SOURCE_GIB", 8), DEST_LIMIT = gib("SPBM_DEST_GIB", 6), BATCH_SPACE = 3000000000ULL;
    auto report = [&](int rank, const char *what) {
        rusage ru; getrusage(RUSAGE_SELF, &ru);
        const u64 s = L.base.states + L.total.states, gen = L.base.moves + L.total.moves + L.base.deals + L.total.deals;
        u64 waitingPos = 0; for (auto &kv : L.waiting) waitingPos += kv.second.positions;
#ifdef INDEXED_SUPPORT
        printf("PRUNED session tests=%llu rejected=%llu limited=%llu (transition counts include rejected exits)\n",
               (unsigned long long)tested.load(), (unsigned long long)rejected.load(), (unsigned long long)limited.load());
#define EXCESS_LABEL "excess transitions"
#else
#define EXCESS_LABEL "repeats"
#endif
        printf("%s t=%.0fs rank %d (layer %d) batch %llu: states %llu, transitions %llu, " EXCESS_LABEL " %llu, wins %llu, waiting segment positions %llu in %zu files, session %.2f M/s, peak RSS %.2f GiB, free disk %.2f GiB\n",
               what, elapsed(), rank, rank / 128, (unsigned long long)L.batch, (unsigned long long)s, (unsigned long long)gen, (unsigned long long)(gen + 1 > s ? gen + 1 - s : 0),
               (unsigned long long)(L.base.wins + L.total.wins), (unsigned long long)waitingPos, L.waiting.size(), session.states / std::max(elapsed(), 1e-9) / 1e6, ru.ru_maxrss / 1048576.0, freeBytes() / 1073741824.0);
        printf("  pages: reached %.2f GiB (packed %.2f), waiting %.2f GiB, packs %llu (%.0f s), unpacks %llu (%.0f s)\n", reachedPool.held() / 1073741824.0, reachedPool.packedBytes / 1073741824.0,
               waitingPool.held() / 1073741824.0, (unsigned long long)(reachedPool.packs + waitingPool.packs), (reachedPool.packNanos + waitingPool.packNanos) / 1e9,
               (unsigned long long)(reachedPool.unpacks + waitingPool.unpacks), (reachedPool.unpackNanos + waitingPool.unpackNanos) / 1e9);
        fflush(stdout);
    };
    while (!L.waiting.empty()) {
        int rank = 1 << 30; for (auto &kv : L.waiting) rank = std::min(rank, kv.second.rank);
#ifdef BENCH_RANK
        if (rank >= BENCH_RANK) { report(rank, "BENCH"); return 20; }
#endif
        // index the segments of this rank; group sections by class
        std::vector<std::string> names, data; std::vector<Section> secs;
        for (auto &kv : L.waiting) if (kv.second.rank == rank) {
            int r; names.push_back(kv.first); data.push_back(checkedSegment(kv.first, kv.second.crc, r, secs, (int)data.size()));
            if (r != rank) FATAL(9, "segment %s has another rank", kv.first.c_str());
        }
        std::map<std::string, std::vector<size_t>> groups;
        for (size_t i = 0; i < secs.size(); i++) { State s; unpack((const u8 *)secs[i].rec.data(), s); groups[classKey(s)].push_back(i); }
        std::vector<std::pair<std::string, std::vector<size_t>>> todo;
        for (auto &g : groups) if (!L.doneKeys.count(std::to_string(rank) + " " + hexKey(g.first))) todo.push_back(g);
        std::stable_sort(todo.begin(), todo.end(), [&](auto &a, auto &b) { return secs[a.second[0]].space < secs[b.second[0]].space; });
        size_t next = 0;
        do {   // one batch per turn; the last one also consumes the segments
            if (stopAsked || elapsed() > seconds) { report(rank, "PAUSED"); printf("PAUSE: %s\n", stopAsked ? "signal" : "time limit"); return 20; }
            if (freeBytes() < MIN_FREE + FREE_MARGIN) { printf("PAUSE: free disk at the reserve\n"); return 20; }
            // choose classes: many small ones together (bounded memory), or one large one with all threads
            std::vector<size_t> pick; u64 space = 0, bytes = 0; const bool large = next < todo.size() && secs[todo[next].second[0]].space >= LARGE;
            while (next < todo.size()) {
                const u64 sp = secs[todo[next].second[0]].space, need = 2 * (sp / 8 + PAGEBYTES);
                if (!pick.empty() && (large || sp >= LARGE || bytes + need > SOURCE_BUDGET || space + sp > BATCH_SPACE || pick.size() >= 20000)) break;
                if (sp / ps::BITS * 24 > SOURCE_BUDGET) FATAL(13, "class of space %llu: even its page table exceeds the budget", (unsigned long long)sp);
                pick.push_back(next++); space += sp; bytes += need;
            }
            std::vector<std::string> lines(pick.size()); std::vector<Tally> stats(pick.size());
            std::atomic<size_t> ran{0}; std::vector<char> finished(pick.size(), 0);
            auto one = [&](size_t j, int nt) {
                if ((heldBytes() > DEST_LIMIT || destClasses > 200000) && ran) return;   // successors already hold much memory: commit what we have first
                const auto &g = todo[pick[j]];
                Class c; State rep; unpack((const u8 *)secs[g.second[0]].rec.data(), rep); setup(c, rep);
                u64 sectionSum = 0; for (size_t i : g.second) { loadSection(data[secs[i].file], secs[i], c); sectionSum += secs[i].positions; }
                const u64 seeds = c.seen.count();
                const auto began = std::chrono::steady_clock::now();
                const u64 packs0 = reachedPool.packs + waitingPool.packs, unpacks0 = reachedPool.unpacks + waitingPool.unpacks;
                stats[j] = closeClass(c, nt);
                if (const char *path = getenv("SPBM_STATS")) if (nt > 1) if (FILE *o = fopen(path, "a")) {   // large classes only
                    fprintf(o, "%d,%llu,%llu,%llu,%.1f,%llu,%llu,%llu,%llu,%llu\n", rank, (unsigned long long)c.codec->space, (unsigned long long)seeds, (unsigned long long)stats[j].states,
                            std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count(), (unsigned long long)reachedPool.peakBytes.load(), (unsigned long long)waitingPool.peakBytes.load(),
                            (unsigned long long)(reachedPool.packs + waitingPool.packs - packs0), (unsigned long long)(reachedPool.unpacks + waitingPool.unpacks - unpacks0), (unsigned long long)destClasses.load()); fclose(o); }
                char l[900];
                snprintf(l, sizeof l, "K %d %s %llu %llu %llu %llu %llu %llu %llu", rank, hexKey(g.first).c_str(), (unsigned long long)c.codec->space, (unsigned long long)seeds,
                         (unsigned long long)stats[j].states, (unsigned long long)stats[j].moves, (unsigned long long)stats[j].deals, (unsigned long long)stats[j].empty, (unsigned long long)stats[j].wins);
                lines[j] = sealed(l); finished[j] = 1; ran++;
                if (stats[j].wins) { printf("WINNING POSITION in class %s\n", hexKey(g.first).c_str()); fflush(stdout); }
            };
            if (large) one(0, threads); else parallel(pick.size(), threads, [&](size_t j) { one(j, 1); });
            // classes skipped for memory go back to the front, in order
            std::vector<std::pair<std::string, std::vector<size_t>>> skipped;
            for (size_t j = 0; j < pick.size(); j++) if (!finished[j]) skipped.push_back(todo[pick[j]]);
            todo.insert(todo.begin() + next, skipped.begin(), skipped.end());
            const u64 batch = L.batch;
            std::string block = flushDest(batch);
            crashPoint("after-segments");
            for (size_t j = 0; j < pick.size(); j++) if (finished[j]) block += lines[j];
            const bool last = next >= todo.size();
            if (last) for (auto &n : names) block += sealed("X " + n);
            block += sealed("C " + std::to_string(batch));
            commit(block);
            crashPoint("after-commit");
            // bring the in-memory view up to date from the lines just written
            for (size_t at = 0; at < block.size();) {
                const size_t nl = block.find('\n', at); const std::string l = block.substr(at, nl - at); at = nl + 1;
                if (l[0] == 'P') { char name[64]; int r; unsigned long long a, b; unsigned crc; sscanf(l.c_str(), "P %63s %d %llu %llu %x", name, &r, &a, &b, &crc); L.waiting[name] = {name, r, a, b, crc}; }
            }
            for (size_t j = 0; j < pick.size(); j++) if (finished[j]) { L.total.add(stats[j]); session.add(stats[j]); L.doneKeys.insert(std::to_string(rank) + " " + hexKey(todo[pick[j]].first)); }
            L.batch++;
            if (last) {
                for (auto &n : names) { L.waiting.erase(n); if (remove((dirPath + "/" + n).c_str())) FATAL(5, "cannot remove %s", n.c_str()); }
                crashPoint("after-delete");
            }
            if (std::chrono::steady_clock::now() - lastPrint > std::chrono::seconds(30)) { lastPrint = std::chrono::steady_clock::now(); report(rank, "progress"); }
            if (last) break;
        } while (true);
    }
    if (!L.done) commit(sealed("D") + sealed("C " + std::to_string(L.batch)));
    report(0, "DONE");
#ifdef INDEXED_SUPPORT
    printf("PRUNED frontier exhausted, no verdict. Visited=%llu wins=%llu\n",
           (unsigned long long)L.total.states, (unsigned long long)L.total.wins);
#else
    printf("COMPLETE unique=%llu wins=%llu\n", (unsigned long long)(L.base.states + L.total.states), (unsigned long long)(L.base.wins + L.total.wins));
#endif
    return 0;
}

#ifndef CHECK_REFERENCE
int main(int argc, char **argv) {
    if (argc < 4) FATAL(2, "usage: spiderbm init|convert|verify|run DECK ...");
    const std::string cmd = argv[1];
#ifdef INDEXED_SUPPORT
    static_assert(INDEXED_SUPPORT > 0);
    if (cmd != "init" && cmd != "run") FATAL(2, "support build accepts only init and run");
    identity = "I support-exit-v1 " + std::to_string(INDEXED_SUPPORT) + " " + argv[2];
    fprintf(stderr, "EXPERIMENTAL PRUNED traversal, no enumeration verdict. Budget %d\n", INDEXED_SUPPORT);
#endif
    readDeck(argv[2]);
    if (cmd == "init") {
        dirPath = argv[3];
        State init; memset(&init, 0, sizeof init);
        for (int i = 0; i < 10; i++) { init.n[i] = origDown[i] + 1; init.down[i] = origDown[i]; memcpy(init.c[i], orig[i], init.n[i]); }
        Class *c = destClass(init); c->seen.set(c->codec->rank(init));
        newDir({});
        return 0;
    }
    if (cmd == "convert" && argc > 4) { dirPath = argv[4]; return convert(argv[3]); }
    if (cmd == "verify" && argc > 4) { dirPath = argv[4]; return verify(argv[3]); }
    if (cmd == "run" && argc > 5) { dirPath = argv[3]; return run(atoi(argv[4]), atof(argv[5])); }
    if (cmd == "dump" && argc > 3) {   // dump DECK RECORDHEX : indices on stdin -> positions of that record's class
        std::string rec; for (const char *h = argv[3]; h[0] && h[1]; h += 2) { unsigned v; sscanf(h, "%2x", &v); rec += (char)v; }
        Class c; State q; unpack((const u8 *)rec.data(), q); setup(c, q); printf("space %llu\n", (unsigned long long)c.codec->space);
        unsigned long long i;
        while (scanf("%llu", &i) == 1) { u8 out[MAXREC + 8]; c.codec->unrank(i, c.down, c.removed, q); const int len = pack(q, out);
            printf("%llu %llu ", i, (unsigned long long)c.codec->rank(q)); for (int k = 0; k < len; k++) printf("%02x", out[k]); printf("\n"); }
        return 0;
    }
    FATAL(2, "bad arguments");
}
#endif
