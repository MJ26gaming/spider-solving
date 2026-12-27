#include <gtest/gtest.h>
#include <fstream>
#include <random>
#include <set>
#include "spider/support.hpp"
#include "spider/exact.hpp"
#include "spider/reference.hpp"
#include "spider/verifier.hpp"
using namespace spider;
using B = Board<10, 13>;

static std::string hex(auto a) { std::string s; char b[3]; for (auto x : a) { snprintf(b, 3, "%02x", x); s += b; } return s; }
TEST(Generator, Sha256KnownAnswers) {
    EXPECT_EQ(hex(sha256("")), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    EXPECT_EQ(hex(sha256("abc")), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    EXPECT_EQ(hex(sha256(std::string(1000, 'a'))), "41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3");
}
TEST(Generator, ValidDistinctDecks) {
    std::set<std::string> s;
    for (int i = 0; i < 2000; ++i) { auto t = deckText(generateDeck("test", i)); EXPECT_NO_THROW(parseDeck(t)); s.insert(t); }
    EXPECT_EQ(s.size(), 2000u);
    EXPECT_NE(deckText(generateDeck("a", 0)), deckText(generateDeck("b", 0)));
    EXPECT_EQ(parseDeck(deckText(generateDeck("a", 7))), generateDeck("a", 7));
}
TEST(Generator, UniformPositions) {  // chi-square of the rank/suit landing in selected slots
    const int N = 40000;
    for (int slot : {0, 53, 54, 103}) {
        std::map<int, int> n;
        for (int i = 0; i < N; ++i) ++n[generateDeck("chi", i)[slot]];
        double x = 0, e = N / 52.0;
        for (int s = 0; s < 4; ++s) for (int r = 1; r <= 13; ++r) { double o = n[makeCard(s, r)]; x += (o - e) * (o - e) / e; }
        EXPECT_LT(x, 100) << slot;  // 51 dof, p ~ 5e-5
    }
}
TEST(Generator, PlspiderPublishedLayout) {
    auto p = initialPosition(plspiderDeck(14934));
    EXPECT_EQ(p.columns[0].size(), 6u);
    EXPECT_EQ(cardText(p.columns[0][0]), "TS"); EXPECT_EQ(cardText(p.columns[0][5]), "5S");
    EXPECT_EQ(cardText(p.columns[1][5]), "2D"); EXPECT_EQ(cardText(p.columns[4][4]), "KH");
    EXPECT_EQ(cardText(p.stock[0]), "6D"); EXPECT_EQ(cardText(p.stock[4]), "AH"); EXPECT_EQ(cardText(p.stock[43]), "QS");
    EXPECT_EQ(cardText(initialPosition(plspiderDeck(1748)).columns[0][5]), "9H");
}
TEST(Reference, InitialDeal) {
    auto p = initialPosition(generateDeck("t", 1));
    for (int c = 0; c < 10; ++c) { EXPECT_EQ(p.columns[c].size(), c < 4 ? 6u : 5u); EXPECT_EQ(p.hidden[c], c < 4 ? 5 : 4); }
    EXPECT_EQ(p.stock.size(), 50u);
    EXPECT_EQ(Position::parse(p.text()), p);
}
static Position P(const char* s) { return Position::parse(s, true); }
TEST(Reference, SuitRestrictions) {
    ReferenceGame g(P("|9S8S7H/|TH/|8D/|/|/|/|/|/|/| - -"));
    EXPECT_TRUE(g.isLegal({0, 2, 1}));    // 7H on 8D
    EXPECT_FALSE(g.isLegal({0, 1, 3}));   // mixed suits do not move together
    EXPECT_TRUE(g.isLegal({0, 3, 1}));    // anything into an empty column
    EXPECT_FALSE(g.isLegal({0, 3, 2}));
    EXPECT_FALSE(g.isLegal({3, 0, 1}));
    g.apply({0, 2, 1});
    EXPECT_TRUE(g.isLegal({0, 1, 2}));    // 9S8S onto TH regardless of suit
    EXPECT_FALSE(g.isLegal({0, 1, 1}));
}
TEST(Reference, HiddenCardsCannotMoveAndGetExposed) {
    ReferenceGame g(P("9S|8S/|9H/|/|/|/|/|/|/|/| - -"));
    EXPECT_FALSE(g.isLegal({0, 2, 2}));
    g.apply({0, 1, 1});
    EXPECT_EQ(g.position().hidden[0], 0);
    g.undo();
    EXPECT_EQ(g.position().hidden[0], 1);
}
TEST(Reference, StockNeedsAllColumns) {
    const char* tenS = "|AS/|3S/|5S/|7S/|9S/|JS/|KS/|AH/|3H/";
    ReferenceGame a(P((std::string(tenS) + "| 2S2S2S2S2S2S2S2S2S2S -").c_str()));
    EXPECT_FALSE(a.isLegal(Move::deal()));
    ReferenceGame b(P((std::string(tenS) + "|5H 2S2S2S2S2S2S2S2S2S2S -").c_str()));
    EXPECT_TRUE(b.isLegal(Move::deal()));
    b.apply(Move::deal());
    for (auto& c : b.position().columns) EXPECT_EQ(c.size(), 2u);
    EXPECT_FALSE(b.isLegal(Move::deal()));
}
TEST(Reference, AutomaticRemoval) {
    ReferenceGame g(P("5H|KSQSJSTS9S8S7S6S5S4S3S2S/|AS/|/|/|/|/|/|/|/| - -"), {13, 1});
    g.apply({1, 0, 1});
    EXPECT_TRUE(g.won());
    EXPECT_EQ(g.position().hidden[0], 0);
    EXPECT_EQ(g.position().text(), "|5H/|/|/|/|/|/|/|/|/| - S");
    // Also when a stock card completes the sequence.
    ReferenceGame d(P("|KSQSJSTS9S8S7S6S5S4S3S2S/|KH/|KH/|KD/|KD/|KC/|KC/|KS/|2H/|2D AS3H3H3H3H3D3D3D3C3C -"));
    d.apply(Move::deal());
    EXPECT_EQ(d.position().completed.size(), 1u);
    EXPECT_TRUE(d.position().columns[0].empty());
}
TEST(Reference, DeadEnd) {
    EXPECT_TRUE(ReferenceGame(P("|KS/|KH/|KD/|KC/|KS/|KH/|KD/|KC/|JH/|JS - -")).deadEnd());
}

// Differential test: random play on both engines, comparing move lists, positions, hash, score, undo.
TEST(Differential, RandomPlayouts) {
    std::mt19937_64 rng(1);
    auto tables = expandWeights(defaultWeights());
    auto b = std::make_unique<B>(); auto fresh = std::make_unique<B>();
    int removed = 0, plies = 0;
    for (int g = 0; g < 400; ++g) {
        // Every other game starts from sorted runs so that removals actually occur.
        Position p = initialPosition(generateDeck("diff", g));
        if (g % 2) {
            p = Position{};
            std::vector<std::vector<Card>> runs;
            for (int s = 0; s < 8; ++s) { std::vector<Card> r; for (int k = 13; k; --k) r.push_back(makeCard(s % 4, k)); runs.push_back(r); }
            p.columns.resize(10); p.hidden.assign(10, 0);
            for (int s = 0; s < 8; ++s) {
                int cut = 1 + int(rng() % 12);
                auto& a = p.columns[rng() % 10]; a.insert(a.end(), runs[s].begin(), runs[s].begin() + cut);
                auto& z = p.columns[rng() % 10]; z.insert(z.end(), runs[s].begin() + cut, runs[s].end());
            }
            for (int c = 0; c < 10; ++c) if (p.columns[c].size() > 3) p.hidden[c] = int(rng() % 3);
            bool pre = false;  // a finished run lying anywhere is unreachable in play (it would have been removed)
            for (auto& c : p.columns) for (size_t e = 13; e <= c.size(); ++e) { bool f = true; for (size_t i = e - 12; i < e; ++i) f &= c[i - 1] == c[i] + 1; pre |= f; }
            if (pre) continue;
        }
        ReferenceGame ref(p);
        b->init(p.stock, tables); b->load(p);
        fresh->init(p.stock, tables);
        std::vector<Undo> undos; std::vector<Packed> trail;
        for (int ply = 0; ply < 250; ++ply, ++plies) {
            auto lm = ref.legalMoves();
            Move mv[B::kMaxMoves + 1];
            int n = b->moves(mv, true);
            if (b->canDeal()) mv[n++] = Move::deal();
            std::set<int> x, y;
            for (auto m : lm) x.insert(m.pack());
            for (int i = 0; i < n; ++i) y.insert(mv[i].pack());
            ASSERT_EQ(x, y);
            ASSERT_EQ(int(y.size()), n);
            if (lm.empty()) break;
            B::Cached k;
            b->cache(k);
            for (int i = 0; i < n; ++i) if (!mv[i].isDeal()) {
                Undo u; int s = 0; std::uint64_t h = 0; Packed before, after;
                b->save(before);
                const bool comp = b->completes(mv[i]);
                if (!comp) b->child(k, mv[i], s, h);
                const int d0 = b->done;
                b->make(mv[i], u);
                ASSERT_EQ(b->done > d0, comp);
                if (!comp) { ASSERT_EQ(s, b->score()); ASSERT_EQ(h, b->hash()); }
                b->unmake(u);
                b->save(after);
                ASSERT_TRUE(before == after);
            }
            Move m = lm[rng() % lm.size()];
            if (m.isDeal() && rng() % 4) m = lm[0];
            Packed s; b->save(s); trail.push_back(s);
            undos.emplace_back();
            b->make(m, undos.back());
            ref.apply(m);
            ref.checkConservation();
            auto q = b->position(), r = ref.position();
            ASSERT_EQ(q.columns, r.columns); ASSERT_EQ(q.hidden, r.hidden); ASSERT_EQ(q.stock, r.stock);
            ASSERT_EQ(b->done, r.completed.size());
            std::ranges::sort(q.completed); std::ranges::sort(r.completed); ASSERT_EQ(q.completed, r.completed);
            fresh->load(r);
            ASSERT_EQ(fresh->hash(), b->hash()); ASSERT_EQ(fresh->score(), b->score());
        }
        removed += b->done;
        while (!undos.empty()) {
            const int sc = b->score();
            b->unmake(undos.back()); undos.pop_back();
            Packed s; b->save(s);
            ASSERT_TRUE(s == trail.back()); trail.pop_back();
            fresh->load(s); ASSERT_EQ(fresh->score(), b->score()); (void)sc;
        }
    }
    EXPECT_GT(removed, 20); EXPECT_GT(plies, 10000);
}

// Reduced games (3 columns, 4 ranks): exhaustive agreement of winnability and state counts.
TEST(Exhaustive, ReducedGames) {
    std::mt19937_64 rng(7);
    int wins = 0, losses = 0;
    for (int g = 0; g < 300; ++g) {
        std::vector<Card> d;
        for (int s = 0; s < 3; ++s) for (int r = 1; r <= 4; ++r) d.push_back(makeCard(s, r));
        std::shuffle(d.begin(), d.end(), rng);
        Position p; p.columns.resize(3);
        for (int i = 0; i < 9; ++i) p.columns[i % 3].push_back(d[i]);
        p.hidden = {2, 2, 2};
        p.stock.assign(d.begin() + 9, d.end());
        auto e = enumerateReachable(p, {4, 3}, 2000000);
        ASSERT_TRUE(e.complete);
        Limits lim; lim.seconds = 60;
        auto x = exactSearch<3, 4>(p, 3, lim, false, false);
        ASSERT_TRUE(x.complete);
        ASSERT_EQ(x.states, e.states); ASSERT_EQ(x.winnable, e.winnable);
        auto c = exactSearch<3, 4>(p, 3, lim, true, true);
        ASSERT_EQ(c.winnable, e.winnable);
        ASSERT_LE(c.states, x.states);
        if (c.winnable) {
            ReferenceGame r(p, {4, 3});
            for (auto m : c.solution) r.apply(m);
            ASSERT_TRUE(r.won());
        }
        (e.winnable ? wins : losses)++;
    }
    EXPECT_GT(wins, 10); EXPECT_GT(losses, 10);
}

// Cutting provably stuck positions must never change the answer.
TEST(Exhaustive, StuckPruningIsSound) {
    std::mt19937_64 rng(11);
    int wins = 0, losses = 0; std::uint64_t crowded = 0, stuck = 0, saved = 0, skipped = 0;
    auto run = [&]<int NC, int NR>(int suits, int perColumn, int games) {
        for (int g = 0; g < games; ++g) {
            std::vector<Card> d;
            for (int s = 0; s < suits; ++s) for (int r = 1; r <= NR; ++r) d.push_back(makeCard(s % 4, r));
            std::shuffle(d.begin(), d.end(), rng);
            Position p; p.columns.resize(NC); p.hidden.assign(NC, perColumn - 1);
            for (int i = 0; i < NC * perColumn; ++i) p.columns[i % NC].push_back(d[i]);
            p.stock.assign(d.begin() + NC * perColumn, d.end());
            ASSERT_EQ(p.stock.size() % NC, 0u);
            Limits lim; lim.seconds = 60;
            lim.nodes = 20000;
            auto x = exactSearch<NC, NR>(p, suits, lim, true, false, false);
            if (!x.complete) { ++skipped; continue; }  // too large to decide by brute force
            auto y = exactSearch<NC, NR>(p, suits, lim, true, false, true, g % 2 ? 5000 : 0);
            ASSERT_TRUE(y.complete);
            ASSERT_EQ(x.winnable, y.winnable) << p.text();
            stuck += y.stuck; crowded += y.crowded; saved += x.states - y.states;
            (x.winnable ? wins : losses)++;
        }
    };
    run.operator()<3, 4>(3, 3, 500);
    run.operator()<4, 4>(3, 2, 400);
    run.operator()<4, 5>(4, 3, 60);
    run.operator()<5, 5>(3, 2, 400);
    run.operator()<4, 4>(4, 2, 200);  // two stock deals
    std::printf("wins=%d losses=%d stuck cuts=%llu states saved=%llu undecided=%llu capacity cuts=%llu\n", wins, losses, (unsigned long long)stuck, (unsigned long long)saved, (unsigned long long)skipped, (unsigned long long)crowded);
    EXPECT_GT(wins, 100); EXPECT_GT(losses, 200); EXPECT_GT(stuck, 1000u);
}

TEST(Verifier, RejectsBadLines) {
    auto d = deckText(generateDeck("dev", 0));
    EXPECT_FALSE(verifySolution(d, "").ok);
    EXPECT_FALSE(verifySolution(d, "D D D D D D").ok);
    EXPECT_FALSE(verifySolution(d, "00 1").ok);
    EXPECT_FALSE(verifySolution(d.substr(2) + d.substr(2, 2), "D").ok);
}
TEST(Verifier, MutatedSolutionsAgreeWithReference) {
    std::mt19937_64 rng(3);
    int solved = 0, rejected = 0;
    for (int i = 0; i < 6; ++i) {
        Deck d = generateDeck("test", i);
        SolverConfig c; Limits l; l.seconds = 20;
        auto r = solve(initialPosition(d), c, l);
        if (r.status != Status::SOLVED) continue;
        ++solved;
        ASSERT_TRUE(verifySolution(deckText(d), movesText(r.solution)).ok);
        for (int t = 0; t < 200; ++t) {
            auto v = r.solution;
            auto at = rng() % v.size();
            if (t % 3 == 0) v.erase(v.begin() + long(at));
            else if (t % 3 == 1) std::swap(v[at], v[rng() % v.size()]);
            else v[at].to = std::uint8_t(rng() % 10);
            bool ok = true;
            ReferenceGame g(initialPosition(d));
            try { for (auto m : v) { if (g.won()) throw std::logic_error("after win"); g.apply(m); } ok = g.won(); } catch (const std::logic_error&) { ok = false; }
            ASSERT_EQ(verifySolution(deckText(d), movesText(v)).ok, ok);
            rejected += !ok;
        }
    }
    EXPECT_GT(solved, 3); EXPECT_GT(rejected, 100);
}
// Card conservation and restarts. Board::position() once dropped completed runs, and no search from such a position could report a win.
struct Won { Deck deck; std::vector<Move> line; };
static const std::vector<Won>& wonGames() {
    static const std::vector<Won> games = [] { std::vector<Won> v; for (int g = 0; g < 16; ++g) { Won w{generateDeck("dev", std::uint64_t(g)), {}}; SolverConfig c; c.algorithm = "beam"; c.beam.width = 400; Limits l; l.seconds = 20;
        const auto r = solve(initialPosition(w.deck), c, l); if (r.status == Status::SOLVED && verifySolution(deckText(w.deck), movesText(r.solution)).ok) { w.line = r.solution; v.push_back(w); } } return v; }();
    return games;
}
static const EvalTables kNone = expandWeights(Weights{});
TEST(Conservation, RestartsAtEveryRunCount) {
    int tried[8] = {}, won[8] = {};
    for (const auto& w : wonGames()) {
        const auto p = initialPosition(w.deck); auto b = std::make_unique<Board<>>(); b->init(p.stock, kNone); b->load(p); Undo u; bool seen[9] = {}; std::vector<Move> line;
        for (std::size_t i = 0; i <= w.line.size() && b->done < 8; ++i) {
            if (!seen[b->done] && i >= 5) {
                seen[b->done] = true; const auto q = b->position(); ASSERT_EQ(q.completed.size(), b->done);
                for (const char* a : {"beam", "exact"}) {
                    if (a[0] == 'e' && b->done < 7) continue;
                    SolverConfig c; c.algorithm = a; c.beam.width = 400; Limits l; l.seconds = 20; const auto r = solve(q, c, l); ++tried[b->done];
                    if (a[0] == 'b') EXPECT_GE(r.stats.bestDone, b->done) << "the reported runs count the whole game"; EXPECT_LE(r.stats.bestDone, 8); if (r.status == Status::SOLVED && a[0] == 'b') EXPECT_EQ(r.stats.bestDone, 8);
                    if (r.status != Status::SOLVED) { ASSERT_NE(r.status, Status::PROVEN_UNSOLVABLE); continue; }
                    auto all = line; all.insert(all.end(), r.solution.begin(), r.solution.end()); ASSERT_TRUE(verifySolution(deckText(w.deck), movesText(all)).ok); ++won[b->done];
                }
            }
            if (i < w.line.size()) { b->make(w.line[i], u); line.push_back(w.line[i]); }
        }
    }
    for (int n = 0; n < 8; ++n) { EXPECT_GT(tried[n], 5) << n; EXPECT_GT(won[n], tried[n] / 2) << "restarts after " << n << " completed runs"; }
    EXPECT_EQ(won[7], tried[7]);
}
TEST(Conservation, SuffixReachesTheWinThroughEveryConversion) {
    std::mt19937 rng(3); int counts[8] = {};
    for (const auto& w : wonGames()) {
        const auto p = initialPosition(w.deck); auto b = std::make_unique<Board<>>(), f = std::make_unique<Board<>>(); b->init(p.stock, kNone); b->load(p); Undo u;
        for (std::size_t i = 0; i < w.line.size(); ++i) {
            if (rng() % 3 == 0) {
                ++counts[b->done]; const auto q = b->position(); Packed s; b->save(s);
                for (int way = 0; way < 4; ++way) {
                    const auto r = way == 1 ? Position::parse(q.text()) : q;
                    if (way == 2) { f->init(p.stock, kNone); f->load(s); } else { f->init(way == 3 ? r.stock : p.stock, kNone); f->load(r); }
                    ASSERT_EQ(f->done, b->done);
                    for (std::size_t j = i; j < w.line.size(); ++j) f->make(w.line[j], u);
                    ASSERT_EQ(f->done, 8) << "way " << way;
                }
                ReferenceGame g(q); for (std::size_t j = i; j < w.line.size(); ++j) g.apply(w.line[j]); ASSERT_TRUE(g.won());
            }
            b->make(w.line[i], u);
        }
        ASSERT_EQ(b->done, 8);
    }
    for (int n = 0; n < 8; ++n) EXPECT_GT(counts[n], 0) << n;
}
TEST(Conservation, ViolationsThrow) {
    const auto& w = wonGames().at(0); const auto p = initialPosition(w.deck); auto b = std::make_unique<Board<>>(); b->init(p.stock, kNone); b->load(p); Undo u;
    for (Move m : w.line) { b->make(m, u); if (b->done == 3) break; }
    ASSERT_EQ(b->done, 3); auto q = b->position(); auto lostRuns = q; lostRuns.completed.clear();  // the old bug
    auto f = std::make_unique<Board<>>(); f->init(p.stock, kNone);
    EXPECT_THROW(f->load(lostRuns), std::logic_error);
    EXPECT_THROW(solve(lostRuns, {}, {}), std::logic_error);
    EXPECT_THROW(Position::parse(lostRuns.text()), std::logic_error);
   
    Packed s; b->save(s); s.done = 0; EXPECT_THROW(f->load(s), std::logic_error);
    s.done = 3; ++s.dealt; EXPECT_THROW(f->load(s), std::logic_error);
   
    b->done = 0; EXPECT_THROW(b->position(), std::logic_error);
    EXPECT_THROW(b->save(s), std::logic_error);
    EXPECT_THROW(b->saveCanonical(s), std::logic_error);
   
}
TEST(Conservation, CensusFindsSubstitutions) {  // total right, one card wrong
    const auto& w = wonGames().at(1); const auto p = initialPosition(w.deck); auto b = std::make_unique<Board<>>(); b->init(p.stock, kNone); b->load(p); Undo u;
    std::mt19937 g(9); int caught = 0;
    for (Move m : w.line) {
        b->make(m, u); if (b->done == 8) break;
        const auto good = b->position(); 
        ASSERT_NO_THROW(good.census("test")); 
        ASSERT_NO_THROW(b->census("test"));
        auto q = good; std::vector<Card*> all; for (auto& c : q.columns) for (auto& k : c) all.push_back(&k); for (auto& k : q.stock) all.push_back(&k);
        Card& x = *all[g() % all.size()]; const Card other = makeCard(int(g() % 4), 1 + int(g() % 13)); if (other == x) continue; x = other;
        
        EXPECT_THROW(q.conserve("test"), std::logic_error); 
        EXPECT_THROW(solve(q, {}, {}), std::logic_error); ++caught;
        if (!good.completed.empty()) { auto r = good; r.completed[0] = (r.completed[0] + 1) % 4; 
        EXPECT_THROW(r.conserve("test"), std::logic_error); }  // a run credited to the wrong suit
        const int c = int(g() % 10); if (b->len[c]) { const Card keep = b->card[c][0]; b->card[c][0] = makeCard((suitOf(keep) + 1) % 4, rankOf(keep)); 
        EXPECT_THROW(b->census("test"), std::logic_error); b->card[c][0] = keep; }
    }
    EXPECT_GT(caught, 50);
}
TEST(OrderRule, Deal266265AndWinningLines) {
    const auto condemned = [](const Board<>& b, const std::vector<Card>& stock, bool order) { const Card* c[10]; int n[10]; for (int i = 0; i < 10; ++i) c[i] = b.card[i], n[i] = b.len[i];
        return Support<10, 13>(c, n, stock.data() + 10 * b.dealt, b.dealsLeft(), order ? b.hidden : nullptr).stuck(); };
    auto b = std::make_unique<Board<>>(); { const auto p = initialPosition(parseDeck("2D9DQS4H3HASKS9H8C6S3D3SAD3SQCKHJH3C3H7D8D2S5C3DKD7STS2D4H3C7SQD2HKC6DAHQCTHKS2C5S6C8S6C7H7DJS8CJDTSQH4SJCAC2S7H2C5DTC6H9CKC5D6S9H4C4CQHAS4D8S7C6H8H9SKH4D8HADQD9S8D5HTC5SKDAC5HTDAH9DJCTDJDJHJS7C6DQS2H5C9C4STH")); b->init(p.stock, kNone); b->load(p); EXPECT_TRUE(condemned(*b, p.stock, true)); EXPECT_FALSE(condemned(*b, p.stock, false)); }
    for (const auto& w : wonGames()) { const auto p = initialPosition(w.deck); b->init(p.stock, kNone); b->load(p); Undo u;
        for (Move m : w.line) { bool event = b->done; for (int c = 0; c < 10; ++c) event |= !b->len[c]; if (event) break; ASSERT_FALSE(condemned(*b, p.stock, true)); b->make(m, u); } }
}
TEST(Solver, ConstructedPositions) {
    // One move from winning.
    std::string seven;
    auto run = [](char s, int from, int to) { std::string t; for (int r = from; r >= to; --r) { t += kRanks[r]; t += s; } return t; };
    Position p = Position::parse("|" + run('S', 13, 2) + "/|AS/|/|/|/|/|/|/|/| - SHHDDCC", true);
    for (const char* a : {"beam", "dfs", "greedy", "bestfirst", "exact", "multistart", "portfolio"}) {
        SolverConfig c; c.algorithm = a; Limits l; l.seconds = 5;
        auto r = solve(p, c, l);
        EXPECT_EQ(r.status, Status::SOLVED) << a;
        ReferenceGame g(p);
        for (auto m : r.solution) g.apply(m);
        EXPECT_TRUE(g.won()) << a;
    }
    // No legal move at all: only the exact solver may call it impossible.
    Position dead = Position::parse("|KS/|KH/|KD/|KC/|KS/|KH/|KD/|KC/|JH/|JS - -", true);
    for (const char* a : {"beam", "dfs", "greedy", "bestfirst"}) {
        SolverConfig c; c.algorithm = a; Limits l; l.seconds = 1;
        EXPECT_EQ(solve(dead, c, l).status, Status::UNKNOWN) << a;
    }
    SolverConfig c; c.algorithm = "exact";
    EXPECT_EQ(solve(dead, c, {}).status, Status::PROVEN_UNSOLVABLE);
    Limits tiny; tiny.nodes = 1;
    EXPECT_EQ(solve(initialPosition(generateDeck("t", 0)), c, tiny).status, Status::UNKNOWN);
}
TEST(Structural, KnownDealsAndGeneralAgreement) {
    // Independently argued to be lost by plspider's author; every other game of that corpus is won.
    EXPECT_TRUE(proveStructurally(plspiderDeck(1748)).unwinnable);
    EXPECT_TRUE(proveStructurally(plspiderDeck(14934)).unwinnable);
    for (int g : {1, 2, 10957, 12177, 24560}) EXPECT_FALSE(proveStructurally(plspiderDeck(g)).unwinnable);
}
