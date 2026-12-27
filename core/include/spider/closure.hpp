// Complete listing of the positions reachable from a deal by legal play, one thread, full byte-for-byte comparison. See tools/closure.cpp for the parallel version.
#pragma once
#include <cstring>
#include <memory>
#include <vector>
#include "spider/board.hpp"
#include "spider/stuck.hpp"
#include "spider/support.hpp"
namespace spider {
struct Closure { bool complete = false, win = false; std::size_t states = 0, stuck = 0, unsupported = 0; int empties = 0, runs = 0, hidden = 99, stage = 0; bool lost() const { return complete && !win; } };
// rules = false: nothing is dropped, so the answer rests on the move generator and byte comparison alone. limit: most positions kept; support: state limit of the support rule (0: not used). Positions dropped by a rule still count for the milestones.
// starts: list the play from all of these together; p must then be the original deal.
inline Closure closure(const Position& p, std::size_t limit, std::size_t support, bool rules = true, const std::vector<Packed>* starts = nullptr) {
    static const EvalTables none = expandWeights(Weights{});
    thread_local auto b = std::make_unique<Board<>>(); thread_local std::vector<Packed> st; thread_local std::vector<std::uint32_t> table;
    b->init(p.stock, none); b->load(p); st.clear(); table.assign(1024, 0);
    Closure r;
    const auto hashOf = [](const Packed& s) { std::uint64_t w[16], h = 0; std::memcpy(w, &s, 128); for (auto x : w) h = mix64(h ^ x) + 0x9e3779b97f4a7c15ull; return h; };
    const auto visit = [&] {
        if (b->done == 8) { r.win = true; return; }
        Packed s; b->saveCanonical(s); std::size_t j = hashOf(s) & (table.size() - 1);
        for (; table[j]; j = (j + 1) & (table.size() - 1)) if (!std::memcmp(&st[table[j] - 1], &s, 128)) return;
        st.push_back(s); table[j] = std::uint32_t(st.size());
        if (st.size() * 2 > table.size()) { table.assign(table.size() * 2, 0); for (std::uint32_t i = 0; i < st.size(); ++i) { std::size_t q = hashOf(st[i]) & (table.size() - 1); while (table[q]) q = (q + 1) & (table.size() - 1); table[q] = i + 1; } }
    };
    if (starts) for (const auto& s : *starts) { b->load(s); visit(); } else visit();
    Move mv[Board<>::kMaxMoves + 1]; Undo u;
    for (std::size_t i = 0; i < st.size() && !r.win; ++i) {
        r.states = st.size(); if (st.size() > limit) return r;
        b->load(Packed(st[i])); const Card* col[10]; int len[10], e = 0; for (int c = 0; c < 10; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; e += !len[c]; }
        r.empties = std::max(r.empties, e); r.runs = std::max(r.runs, int(b->done)); r.hidden = std::min(r.hidden, b->hiddenTotal()); r.stage = std::max(r.stage, int(b->dealt));
        const Card* stk = p.stock.data() + b->dealt * 10;
        if (rules && !e && provablyStuck<10, 13>(col, len, stk, b->dealsLeft())) { ++r.stuck; continue; }
        if (support && supportProof<10, 13>(col, len, stk, b->dealsLeft(), support).lost) { ++r.unsupported; continue; }
        int n = b->moves(mv, true); if (b->canDeal()) mv[n++] = Move::deal();
        for (int m = 0; m < n; ++m) { b->make(mv[m], u); visit(); b->unmake(u); }
    }
    r.states = st.size(); r.complete = !r.win;
    return r;
}
}  // namespace spider
