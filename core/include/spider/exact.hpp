// Exhaustive reachability search. Every legal move is considered, states are stored in full and
// compared byte for byte, so an exhausted search is a proof (modulo implementation errors, which
// the reference-engine re-enumeration is there to catch).
#pragma once
#include <algorithm>
#include <chrono>
#include <memory>
#include "spider/board.hpp"
#include "spider/search.hpp"
#include "spider/stuck.hpp"
namespace spider {
struct ExactResult {
    bool winnable = false, complete = false, interrupted = false;
    std::uint64_t states = 0, expanded = 0, generated = 0, stuck = 0, crowded = 0;
    std::size_t memory = 0;
    std::vector<Move> solution;
};
template <int NC, int NR>
ExactResult exactSearch(const Position& p, int goal, const Limits& lim, bool canonical, bool stopAtWin = true, bool prune = false, std::size_t capacityStates = 0) {
    ExactResult r;
    static const EvalTables tables = expandWeights(Weights{});
    auto bp = std::make_unique<Board<NC, NR>>();
    auto& b = *bp;
    std::vector<Card> stock = p.stock;
    b.init(stock, tables);
    b.load(p);
    std::vector<Packed> states;
    std::vector<std::pair<std::uint32_t, std::uint16_t>> parent;
    std::vector<std::uint32_t> table(1024, ~0u);
    auto hashOf = [](const Packed& s) {
        std::uint64_t w[16], h = 0;
        std::memcpy(w, &s, 128);
        for (auto x : w) h = mix64(h ^ x) + 0x9e3779b97f4a7c15ull;
        return h;
    };
    auto save = [&](Packed& s) { if (canonical) b.saveCanonical(s); else b.save(s); };
    auto add = [&](const Packed& s, std::uint32_t par, Move m) {
        std::size_t mask = table.size() - 1, i = hashOf(s) & mask;
        for (; table[i] != ~0u; i = (i + 1) & mask) if (states[table[i]] == s) return;
        table[i] = std::uint32_t(states.size());
        states.push_back(s);
        parent.emplace_back(par, m.pack());
        if (states.size() * 2 > table.size()) {
            table.assign(table.size() * 2, ~0u);
            mask = table.size() - 1;
            for (std::uint32_t k = 0; k < states.size(); ++k) {
                std::size_t j = hashOf(states[k]) & mask;
                while (table[j] != ~0u) j = (j + 1) & mask;
                table[j] = k;
            }
        }
    };
    Packed s;
    save(s);
    add(s, ~0u, Move::deal());
    auto mv = std::make_unique<Move[]>(Board<NC, NR>::kMaxMoves + 1);
    const auto t0 = std::chrono::steady_clock::now();
    auto finish = [&] { r.states = states.size(); r.memory = states.capacity() * 128 + parent.capacity() * 8 + table.capacity() * 4; };
    for (std::uint32_t i = 0; i < states.size(); ++i) {
        if ((i & 1023) == 0) {
            finish();
            if (lim.stop && *lim.stop) { r.interrupted = true; return r; }
            if (r.memory * 2 > lim.memory && states.size() + 100000 > states.capacity()) return r;
            if (r.expanded >= lim.nodes || std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() > lim.seconds) return r;
        }
        const Packed cur = states[i];
        b.load(cur);
        if (b.done == goal) {
            if (!r.winnable) {
                r.winnable = true;
                for (std::uint32_t k = i; parent[k].first != ~0u; k = parent[k].first) r.solution.push_back(Move::unpack(parent[k].second));
                std::ranges::reverse(r.solution);
            }
            if (stopAtWin) {
                // Canonical states permute columns, so recorded moves would refer to relabelled ones.
                if (canonical) r.solution = relabel<NC, NR>(p, states, parent, i, tables);
                finish();
                return r;
            }
        }
        if (prune) {  // sound: such a position can never complete a run
            const Card* col[NC];
            int len[NC];
            for (int c = 0; c < NC; ++c) { col[c] = b.card[c]; len[c] = b.len[c]; }
            if (provablyStuck<NC, NR>(col, len, stock.data() + b.dealt * NC, b.dealsLeft())) { ++r.stuck; continue; }
            if (capacityStates && capacityProof<NC, NR>(col, len, stock.data() + b.dealt * NC, b.dealsLeft(), capacityStates).unwinnable) { ++r.crowded; continue; }
        }
        ++r.expanded;
        int n = b.moves(mv.get(), true);
        if (b.canDeal()) mv[n++] = Move::deal();
        for (int j = 0; j < n; ++j) {
            Undo u;
            b.make(mv[j], u);
            ++r.generated;
            save(s);
            b.unmake(u);
            add(s, i, mv[j]);
        }
    }
    finish();
    r.complete = true;
    return r;
}
// Rebuild a playable line by matching canonical successors along the parent chain.
template <int NC, int NR, class P>
std::vector<Move> relabel(const Position& p, const std::vector<Packed>& states, const P& parent, std::uint32_t goal, const EvalTables& tables) {
    std::vector<std::uint32_t> chain;
    for (std::uint32_t k = goal; k != ~0u; k = parent[k].first) chain.push_back(k);
    std::ranges::reverse(chain);
    auto b = std::make_unique<Board<NC, NR>>();
    std::vector<Card> stock = p.stock;
    b->init(stock, tables);
    b->load(p);
    auto mv = std::make_unique<Move[]>(Board<NC, NR>::kMaxMoves + 1);
    std::vector<Move> out;
    for (std::size_t c = 1; c < chain.size(); ++c) {
        int n = b->moves(mv.get(), true);
        if (b->canDeal()) mv[n++] = Move::deal();
        for (int j = 0; j < n; ++j) {
            Undo u;
            Packed s;
            b->make(mv[j], u);
            b->saveCanonical(s);
            if (s == states[chain[c]]) { out.push_back(mv[j]); break; }
            b->unmake(u);
        }
        if (out.size() != c) throw std::logic_error("canonical chain broken");
    }
    return out;
}
}  // namespace spider
