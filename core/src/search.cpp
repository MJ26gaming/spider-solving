#include "spider/search.hpp"
#include <algorithm>
#include <chrono>
#include <climits>
#include <memory>
#include <queue>
#include "spider/board.hpp"
#include "spider/exact.hpp"
namespace spider {
constexpr Zobrist makeZ() { return Zobrist(); }
const Zobrist kZobrist = makeZ();
const char* statusName(Status s) {
    static const char* n[] = {"SOLVED", "PROVEN_UNSOLVABLE", "UNKNOWN", "ERROR", "INTERRUPTED"};
    return n[int(s)];
}
namespace {
using B = Board<10, 13>;
using Clock = std::chrono::steady_clock;

struct Budget {
    Limits lim;
    Clock::time_point t0 = Clock::now();
    bool interrupted = false;
    double elapsed() const { return std::chrono::duration<double>(Clock::now() - t0).count(); }
    bool out(const Stats& s) {
        if (lim.stop && lim.stop->load(std::memory_order_relaxed)) interrupted = true;
        return interrupted || s.expanded >= lim.nodes || elapsed() >= lim.seconds;
    }
};

// Open-addressing set of 64-bit fingerprints. A collision silently drops a state, which is
// acceptable in heuristic search only.
class HashSet {
public:
    void reset(std::size_t expect) {
        std::size_t cap = std::bit_ceil(std::max<std::size_t>(expect * 2, 1024));
        if (cap > slots_.size()) slots_.assign(cap, 0), mask_ = cap - 1;
        else { mask_ = cap - 1; std::fill_n(slots_.begin(), cap, 0); }
        n_ = 0;
    }
    bool contains(std::uint64_t h) const {
        h += !h;
        for (std::size_t i = h & mask_;; i = (i + 1) & mask_) { if (slots_[i] == h) return true; if (!slots_[i]) return false; }
    }
    bool insert(std::uint64_t h) {
        h += !h;
        for (std::size_t i = h & mask_;; i = (i + 1) & mask_) {
            if (slots_[i] == h) return false;
            if (!slots_[i]) { slots_[i] = h; if (++n_ * 2 > mask_) grow(); return true; }
        }
    }
    std::size_t size() const { return n_; }
    std::size_t bytes() const { return slots_.size() * 8; }
private:
    void grow() {
        std::vector<std::uint64_t> old(slots_.begin(), slots_.begin() + std::ptrdiff_t(mask_ + 1));
        slots_.assign(old.size() * 2, 0);
        mask_ = slots_.size() - 1;
        for (auto h : old) if (h) { std::size_t i = h & mask_; while (slots_[i]) i = (i + 1) & mask_; slots_[i] = h; }
    }
    std::vector<std::uint64_t> slots_;
    std::size_t mask_ = 0, n_ = 0;
};

struct Node { std::uint32_t parent; std::uint16_t move; };
constexpr std::uint32_t kRoot = ~0u;
std::vector<Move> path(const std::vector<Node>& nodes, std::uint32_t i) {
    std::vector<Move> v;
    for (; i != kRoot; i = nodes[i].parent) v.push_back(Move::unpack(nodes[i].move));
    std::ranges::reverse(v);
    return v;
}

class Beam {
public:
    Beam(const Position& p, const EvalTables& t) : root_(p), stock_(p.stock), tables_(t) { b_.init(stock_, tables_); }

    bool run(const BeamConfig& cfg, Budget& bud, Stats& st, std::vector<Move>& sol) {
        const std::size_t W = std::size_t(cfg.width);
        nodes_.clear(); cur_.clear();
        b_.load(root_);
        Packed p0;
        b_.save(p0);
        cur_.push_back({p0, kRoot});
        st.width = cfg.width;
        for (int stage = 5 - b_.dealsLeft(); !cur_.empty(); ++stage) {
            const bool last = stage >= 5;
            st.deepestStage = std::max(st.deepestStage, stage);
            perm_.reset(W * 16);
            pool_.clear();
            int poolCut = INT_MIN, poolBest = INT_MIN, stale = 0, best = INT_MIN;
            const int maxDepth = last ? cfg.endDepth : cfg.depth, patience = last ? cfg.endPatience : cfg.patience;
            for (int depth = 0; depth < maxDepth && !cur_.empty() && stale < patience; ++depth) {
                ++stale;
                tmp_.reset(std::min(cur_.size() * 12, W * 4));
                cand_.clear();
                int candCut = INT_MIN;
                for (std::uint32_t i = 0; i < cur_.size(); ++i) {
                    if ((i & 63) == 0 && bud.out(st)) return false;
                    b_.load(cur_[i].p);
                    if (depth == 0) perm_.insert(b_.hash());
                    ++st.expanded;
                    const int n = b_.moves(mv_, false);
                    B::Cached k;
                    b_.cache(k);
                    if (k.empties > st.maxEmpty) { st.maxEmpty = k.empties; st.emptyLine = path(nodes_, cur_[i].node); }
                    st.leastHidden = std::min(st.leastHidden, b_.hiddenTotal());
                    for (int j = 0; j < n; ++j) {
                        int s; std::uint64_t h;
                        if (b_.completes(mv_[j])) {
                            Undo u;
                            b_.make(mv_[j], u);
                            s = b_.score(); h = b_.hash();
                            if (b_.done > st.bestDone) { st.bestDone = b_.done; st.runLine = path(nodes_, cur_[i].node); st.runLine.push_back(mv_[j]); }
                            const bool win = b_.done == 8;
                            b_.unmake(u);
                            if (win) {
                                sol = path(nodes_, cur_[i].node);
                                sol.push_back(mv_[j]);
                                return true;
                            }
                        } else {
                            s = b_.childScore(k, mv_[j]);
                            // Cannot reach the next frontier: W better candidates already exist.
                            if (s + cfg.noise < candCut) { ++st.generated; continue; }
                            h = b_.childHash(k, mv_[j]);
                        }
                        ++st.generated;
                        if (perm_.contains(h) || !tmp_.insert(h)) { ++st.duplicates; continue; }
                        cand_.push_back({s + jitter(h, cfg), i, mv_[j].pack(), h});
                        if (cand_.size() >= 2 * W + 64) candCut = cut(W);
                    }
                    if (b_.canDeal()) {  // the board is reloaded next, so no unmake
                        Undo u;
                        b_.make(Move::deal(), u);
                        const int s = b_.score() + jitter(b_.hash(), cfg);
                        if (s > poolCut) {
                            pool_.push_back({s, cur_[i].node, {}});
                            b_.save(pool_.back().p);
                            if (s > poolBest) { poolBest = s; stale = 0; }
                            if (pool_.size() >= 2 * W + 16) poolCut = trim(W);
                        }
                    }
                }
                if (cand_.size() > W) cut(W);
                if (last) for (auto& c : cand_) if (c.score > best) { best = c.score; stale = 0; }
                std::ranges::sort(cand_, [](auto& a, auto& b) { return a.parent != b.parent ? a.parent < b.parent : a.move < b.move; });
                next_.clear();
                std::uint32_t loaded = ~0u;
                for (auto& c : cand_) {
                    perm_.insert(c.hash);
                    if (c.parent != loaded) b_.load(cur_[loaded = c.parent].p);
                    Undo u;
                    b_.make(Move::unpack(c.move), u);
                    nodes_.push_back({cur_[c.parent].node, c.move});
                    next_.push_back({{}, std::uint32_t(nodes_.size() - 1)});
                    b_.save(next_.back().p);
                    b_.unmake(u);
                }
                cur_.swap(next_);
                st.peakMemory = std::max(st.peakMemory, perm_.bytes() + tmp_.bytes() + nodes_.capacity() * sizeof(Node) +
                    (cur_.capacity() + next_.capacity()) * sizeof(Item) + cand_.capacity() * sizeof(Cand) + pool_.capacity() * sizeof(Pool));
                st.ttSize = std::max<std::uint64_t>(st.ttSize, perm_.size());
            }
            if (last) return false;
            trim(W);
            cur_.clear();
            for (auto& e : pool_) {
                nodes_.push_back({e.node, Move::deal().pack()});
                cur_.push_back({e.p, std::uint32_t(nodes_.size() - 1)});
            }
        }
        return false;
    }

private:
    struct Item { Packed p; std::uint32_t node; };
    struct Cand { int score; std::uint32_t parent; std::uint16_t move; std::uint64_t hash; };
    struct Pool { int score; std::uint32_t node; Packed p; };
    static int jitter(std::uint64_t h, const BeamConfig& c) { return c.noise ? int(mix64(h ^ c.seed) % std::uint64_t(c.noise)) : 0; }
    int cut(std::size_t W) {  // keep the best W candidates; returns the worst kept score
        std::nth_element(cand_.begin(), cand_.begin() + std::ptrdiff_t(W) - 1, cand_.end(), [](auto& a, auto& b) { return a.score != b.score ? a.score > b.score : a.hash < b.hash; });
        cand_.resize(W);
        return cand_.back().score;
    }
    int trim(std::size_t W) {
        if (pool_.size() <= W) return INT_MIN;
        std::nth_element(pool_.begin(), pool_.begin() + std::ptrdiff_t(W), pool_.end(), [](auto& a, auto& b) { return a.score != b.score ? a.score > b.score : a.node < b.node; });
        const int cut = pool_[W].score;
        pool_.resize(W);
        return cut;
    }
    Position root_;
    std::vector<Card> stock_;
    const EvalTables& tables_;
    B b_;
    Move mv_[B::kMaxMoves];
    std::vector<Node> nodes_;
    std::vector<Item> cur_, next_;
    std::vector<Cand> cand_;
    std::vector<Pool> pool_;
    HashSet perm_, tmp_;
};

// Depth-first search with make/unmake, a lossy visited table and a score-slack window.
// Backtracking disabled gives the plain greedy player.
Result depthFirst(const Position& p, const SolverConfig& cfg, Budget& bud, bool backtrack) {
    Result r;
    auto tables = expandWeights(cfg.weights);
    auto bp = std::make_unique<B>();
    B& b = *bp;
    std::vector<Card> stock = p.stock;
    b.init(stock, tables);
    b.load(p);
    const std::size_t cap = std::bit_floor(std::max<std::size_t>(1024, std::min(cfg.ttEntries, bud.lim.memory / 8)));
    std::vector<std::uint64_t> tt(cap);  // direct mapped, always replace: may forget, never blocks wrongly except on collision
    r.stats.peakMemory = cap * 8;
    r.stats.ttSize = cap;
    struct Child { int score; std::uint16_t move; };
    struct Frame { std::vector<Child> kids; std::size_t next = 0; Undo undo; int best = INT_MIN; bool made = false; };
    std::vector<Frame> stack(1);
    std::vector<Move> line;
    Move mv[B::kMaxMoves];
    auto expand = [&](Frame& f) {
        ++r.stats.expanded;
        f.kids.clear(); f.next = 0;
        const int n = b.moves(mv, false);
        B::Cached k;
        b.cache(k);
        for (int j = 0; j < n; ++j) {
            int s; std::uint64_t h;
            if (b.completes(mv[j])) { Undo u; b.make(mv[j], u); s = b.score() + 1000; h = b.hash(); b.unmake(u); }
            else b.child(k, mv[j], s, h);
            ++r.stats.generated; ++r.stats.ttLookups;
            if (tt[h & (cap - 1)] == h) { ++r.stats.duplicates; continue; }
            if (s >= f.best - cfg.slack) f.kids.push_back({s, mv[j].pack()});
        }
        std::ranges::sort(f.kids, [](auto& a, auto& c) { return a.score > c.score; });
        if (b.canDeal()) f.kids.push_back({INT_MIN, Move::deal().pack()});
    };
    tt[b.hash() & (cap - 1)] = b.hash();
    stack[0].best = b.score();
    expand(stack[0]);
    while (!stack.empty()) {
        if ((r.stats.expanded & 63) == 0 && bud.out(r.stats)) break;
        Frame& f = stack.back();
        if (f.next >= f.kids.size() || line.size() > 1500) {
            if (!backtrack) break;
            if (f.made) { b.unmake(f.undo); line.pop_back(); }
            stack.pop_back();
            continue;
        }
        const Move m = Move::unpack(f.kids[f.next++].move);
        Undo u;
        b.make(m, u);
        const std::uint64_t h = b.hash();
        if (tt[h & (cap - 1)] == h) { b.unmake(u); continue; }
        tt[h & (cap - 1)] = h;
        line.push_back(m);
        r.stats.bestDone = std::max(r.stats.bestDone, int(b.done));
        r.stats.deepestStage = std::max(r.stats.deepestStage, 5 - b.dealsLeft());
        if (b.done == 8) { r.status = Status::SOLVED; r.solution = line; return r; }
        const int best = m.isDeal() ? b.score() : std::max(f.best, b.score());
        stack.emplace_back();
        stack.back().undo = u; stack.back().made = true; stack.back().best = best;
        expand(stack.back());
    }
    return r;
}

Result bestFirst(const Position& p, const SolverConfig& cfg, Budget& bud) {
    Result r;
    auto tables = expandWeights(cfg.weights);
    auto bp = std::make_unique<B>();
    B& b = *bp;
    std::vector<Card> stock = p.stock;
    b.init(stock, tables);
    b.load(p);
    std::vector<Node> nodes;
    std::vector<Packed> states;
    HashSet seen;
    seen.reset(1 << 16);
    using E = std::pair<int, std::uint32_t>;
    std::priority_queue<E> open;
    auto add = [&](std::uint32_t parent, Move m) {
        if (!seen.insert(b.hash())) { ++r.stats.duplicates; return; }
        nodes.push_back({parent, m.pack()});
        states.emplace_back();
        b.save(states.back());
        open.emplace(b.score() + cfg.dealBonus * b.dealt, std::uint32_t(states.size() - 1));
    };
    add(kRoot, Move::deal());
    Move mv[B::kMaxMoves];
    while (!open.empty()) {
        if ((r.stats.expanded & 63) == 0) {
            r.stats.peakMemory = states.capacity() * sizeof(Packed) + nodes.capacity() * sizeof(Node) + seen.bytes() + open.size() * sizeof(E);
            if (bud.out(r.stats)) break;
            if (r.stats.peakMemory * 3 / 2 > bud.lim.memory) { r.note = "memory limit"; break; }
        }
        const auto id = open.top().second;
        open.pop();
        b.load(states[id]);
        ++r.stats.expanded;
        r.stats.deepestStage = std::max(r.stats.deepestStage, 5 - b.dealsLeft());
        int n = b.moves(mv, false);
        if (b.canDeal()) mv[n++] = Move::deal();
        for (int j = 0; j < n; ++j) {
            Undo u;
            b.make(mv[j], u);
            ++r.stats.generated;
            r.stats.bestDone = std::max(r.stats.bestDone, int(b.done));
            if (b.done == 8) {
                auto v = path(nodes, id);
                v.erase(v.begin());  // sentinel root entry
                v.push_back(mv[j]);
                r.solution = v; r.status = Status::SOLVED;
                return r;
            }
            add(id, mv[j]);
            b.unmake(u);
        }
    }
    return r;
}

Result beamFamily(const Position& p, const SolverConfig& cfg, Budget& bud) {
    Result r;
    auto tables = expandWeights(cfg.weights);
    auto beam = std::make_unique<Beam>(p, tables);
    BeamConfig bc = cfg.beam;
    const bool single = cfg.algorithm == "beam", multi = cfg.algorithm == "multistart";
    if (cfg.algorithm == "portfolio") bc.width = cfg.firstWidth;
    if (multi && !bc.noise) bc.noise = 60;
    const std::size_t memWidth = bud.lim.memory / 3000;  // conservative bytes per unit of width
    for (int attempt = 0;; ++attempt) {
        bc.width = int(std::min<std::size_t>({std::size_t(bc.width), std::size_t(cfg.maxWidth), std::max<std::size_t>(memWidth, 1)}));
        ++r.stats.attempts;
        if (beam->run(bc, bud, r.stats, r.solution)) { r.status = Status::SOLVED; break; }
        if (single || bud.out(r.stats)) break;
        bc.seed = mix64(cfg.beam.seed + std::uint64_t(attempt) + 1);
        if (!multi) {
            if (bc.width >= cfg.maxWidth || std::size_t(bc.width) >= memWidth) bc.noise = std::max(bc.noise + 20, 40);
            bc.width *= cfg.growth;
        }
    }
    return r;
}
}  // namespace

Result solve(const Position& p, const SolverConfig& cfg, const Limits& lim) {
    Budget bud{lim};
    Result r;
    const auto& a = cfg.algorithm;
    if (p.columns.size() != 10) throw std::invalid_argument("solver needs ten columns");
    p.conserve("solve");
    if (a == "portfolio" || a == "beam" || a == "multistart") r = beamFamily(p, cfg, bud);
    else if (a == "greedy") r = depthFirst(p, cfg, bud, false);
    else if (a == "dfs") r = depthFirst(p, cfg, bud, true);
    else if (a == "bestfirst") r = bestFirst(p, cfg, bud);
    else if (a == "exact" || a == "proof") {  // proof: exact search that also cuts provably stuck positions
        auto e = exactSearch<10, 13>(p, 8, lim, cfg.canonical, true, a == "proof", cfg.capacityStates);
        r.status = e.winnable ? Status::SOLVED : e.complete ? Status::PROVEN_UNSOLVABLE : e.interrupted ? Status::INTERRUPTED : Status::UNKNOWN;
        r.solution = e.solution;
        r.stats.expanded = e.expanded; r.stats.generated = e.generated; r.stats.duplicates = e.generated + 1 - e.states;
        r.stats.peakMemory = e.memory; r.stats.ttSize = e.states;
        r.note = "states=" + std::to_string(e.states) + " stuck=" + std::to_string(e.stuck) + " crowded=" + std::to_string(e.crowded);
    } else throw std::invalid_argument("unknown algorithm " + a);
    if (bud.interrupted && r.status == Status::UNKNOWN) r.status = Status::INTERRUPTED;
    r.method = a;
    r.stats.seconds = bud.elapsed();
    return r;
}
}  // namespace spider
