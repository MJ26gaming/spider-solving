// supportlines LIMIT THREADS < "id deck moves": the support rule on every position of known winning lines, at every stock stage. Any condemned position would be an error in the rule or its code.
#include <atomic>
#include <iostream>
#include <mutex>
#include <thread>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/support.hpp"
using namespace spider;
int main(int, char** a) {
    const std::size_t lim = std::size_t(atoll(a[1])); std::vector<std::string> in; for (std::string l; std::getline(std::cin, l);) in.push_back(l);
    std::atomic<std::size_t> next{0}, open[6] = {}, over[6] = {}, bad{0}; std::vector<std::jthread> pool; static const EvalTables none = expandWeights(Weights{});
    for (int k = 0; k < atoi(a[2]); ++k) pool.emplace_back([&] { for (std::size_t i; (i = next++) < in.size();) {
        const auto x = in[i].find(' '), y = in[i].find(' ', x + 1); const auto p = initialPosition(parseDeck(in[i].substr(x + 1, y - x - 1)));
        auto b = std::make_unique<Board<>>(); b->init(p.stock, none); b->load(p); Undo u;
        const auto test = [&] { const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; }
            const auto r = supportProof<10, 13>(col, len, p.stock.data() + b->dealt * 10, b->dealsLeft(), lim); if (r.lost) { ++bad; std::cout << "CONDEMNED A WINNABLE POSITION " << in[i].substr(0, x) << std::endl; } else if (r.limit) ++over[b->dealt]; else ++open[b->dealt]; };
        test(); for (Move m : parseMoves(in[i].substr(y + 1))) { b->make(m, u); if (b->done < 8) test(); }
        if (b->done != 8) std::cout << "not a win " << in[i].substr(0, x) << std::endl; } });
    pool.clear(); for (int s = 0; s < 6; ++s) std::cout << "stage " << s << ": not condemned " << open[s] << ", over limit " << over[s] << "\n"; std::cout << "winning lines " << in.size() << ", condemned " << bad << std::endl;
}
