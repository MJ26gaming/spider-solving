// earlysplit ROW COUNT CAP SEED [BUDGET=400] [PICK=0] < "id deck": random starting lines for gpubeam just after stock row ROW.
// Lists the play stage by stage (all legal moves, full positions compared); where a stage starts from or grows beyond CAP positions it goes on from a random part. Then COUNT random positions after row ROW, those condemned by the support rule left out.
// PICK, for experiments: 0 random; 1 the best COUNT by the ordinary evaluation of the beam; 2 the worst COUNT. The rank of the start among all positions listed is part of its name: id#e<number>_<rank>_<positions>.
// With PICK=0 no evaluation is used: early positions that a beam would throw away have the same chance as the others. stderr: size of each stage, * if it was cut.
#include <iostream>
#include <memory>
#include <random>
#include <unordered_map>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/support.hpp"
using namespace spider;
struct N { std::int32_t parent; Move m; };
int main(int argc, char** a) {
    const int row = atoi(a[1]); const std::size_t count = std::size_t(atoll(a[2])), cap = std::size_t(atoll(a[3])); const std::size_t budget = argc > 5 ? std::size_t(atoll(a[5])) : 400; const int pick = argc > 6 ? atoi(a[6]) : 0; static const EvalTables none = expandWeights(defaultWeights());
    std::string id, deck;
    while (std::cin >> id >> deck) {
        std::mt19937_64 g(std::uint64_t(atoll(a[4]))); const auto p = initialPosition(parseDeck(deck)); auto b = std::make_unique<Board<>>(); b->init(p.stock, none); b->load(p); Move mv[Board<>::kMaxMoves + 1]; Undo u;
        struct H { std::size_t operator()(const std::string& s) const { return std::hash<std::string_view>{}(s); } };
        const auto text = [](const Packed& s) { return std::string(reinterpret_cast<const char*>(&s), sizeof s); }; const auto board = [](const std::string& s) { Packed q; std::memcpy(&q, s.data(), sizeof q); return q; };
        std::vector<N> node{{-1, {}}}; std::vector<std::pair<std::string, std::int32_t>> layer; { Packed s; b->saveCanonical(s); layer.push_back({text(s), 0}); } std::cerr << id;
        for (int stage = 0; stage < row; ++stage) {
            std::unordered_map<std::string, std::int32_t, H> seen, next; std::vector<std::pair<const std::string*, std::int32_t>> todo; bool cut = false; std::shuffle(layer.begin(), layer.end(), g);
            // one start after another, so that a cut stage still contains complete play from random starts; a random open position is taken each time
            for (std::size_t i = 0; i < layer.size() && !cut; ++i) { auto [it, f] = seen.emplace(layer[i].first, layer[i].second); if (!f) continue; todo.assign(1, {&it->first, it->second});
                while (!todo.empty()) { if (seen.size() >= cap) { cut = true; break; }
                    std::swap(todo[g() % todo.size()], todo.back()); const auto [s, at] = todo.back(); todo.pop_back(); const Packed here = board(*s); b->load(here);
                    if (b->canDeal()) { b->make(Move::deal(), u); Packed w; b->saveCanonical(w); if (auto t = text(w); !next.contains(t)) { node.push_back({at, Move::deal()}); next.emplace(std::move(t), std::int32_t(node.size() - 1)); } b->unmake(u); }
                    const int n = b->moves(mv, true); for (int j = 0; j < n; ++j) { b->make(mv[j], u); Packed w; b->saveCanonical(w); b->unmake(u); auto t = text(w); if (seen.contains(t)) continue; node.push_back({at, mv[j]}); auto [x, ok] = seen.emplace(std::move(t), std::int32_t(node.size() - 1)); todo.push_back({&x->first, x->second}); } } }
            std::cerr << ' ' << seen.size() << (cut ? "*" : ""); layer.clear(); for (auto& [k, v] : next) layer.push_back({k, v}); std::sort(layer.begin(), layer.end());
        }
        std::shuffle(layer.begin(), layer.end(), g); std::size_t n = 0, dead = 0;
        std::vector<std::pair<int, std::size_t>> order; for (std::size_t i = 0; i < layer.size(); ++i) { b->load(board(layer[i].first)); order.push_back({-b->score(), i}); } { auto o = order; std::sort(o.begin(), o.end()); for (std::size_t i = 0; i < o.size(); ++i) order[o[i].second].second = i; }  // now: rank of layer[i]
        { std::vector<std::size_t> idx(layer.size()); for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i; if (pick) std::sort(idx.begin(), idx.end(), [&](auto x, auto y) { return pick == 1 ? order[x].second < order[y].second : order[x].second > order[y].second; });
          std::vector<std::pair<std::string, std::int32_t>> l2; std::vector<std::pair<int, std::size_t>> o2; for (auto i : idx) { l2.push_back(std::move(layer[i])); o2.push_back(order[i]); } layer.swap(l2); order.swap(o2); } for (std::size_t li = 0; li < layer.size(); ++li) { auto& [s, at] = layer[li]; if (n == count) break; b->load(board(s)); const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) col[c] = b->card[c], len[c] = b->len[c];
            if (supportProof<10, 13>(col, len, p.stock.data() + 10 * b->dealt, b->dealsLeft(), budget, b->hidden).lost) { ++dead; continue; }
            std::vector<Move> l; for (auto j = at; j > 0; j = node[std::size_t(j)].parent) l.push_back(node[std::size_t(j)].m); std::reverse(l.begin(), l.end()); std::string t = movesText(l); for (char& c : t) if (c == ' ') c = ','; std::cout << id << "#e" << n++ << '_' << order[li].second << '_' << layer.size() << ' ' << deck << ' ' << t << '\n'; }
        std::cerr << " starts " << layer.size() << " written " << n << " condemned " << dead << std::endl;
    }
}
