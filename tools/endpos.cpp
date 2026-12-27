// endpos SUPPORT BEAMWIDTH TRIES < "id#n deck m1,m2,...": what is known about the exact position after the moves. Support rule (proof of loss of this POSITION, not of the deal), then beams with different noise.
#include <iostream>
#include <memory>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
#include "spider/support.hpp"
#include "spider/verifier.hpp"
using namespace spider;
int main(int, char** a) {
    std::string id, d, m; static const EvalTables none = expandWeights(Weights{});
    while (std::cin >> id >> d >> m) {
        for (char& c : m) if (c == ',') c = ' ';
        const auto line = parseMoves(m); const auto p = initialPosition(parseDeck(d)); auto b = std::make_unique<Board<>>(); b->init(p.stock, none); b->load(p); Undo u; for (Move x : line) b->make(x, u);
        const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; }
        const auto r = supportProof<10, 13>(col, len, p.stock.data() + b->dealt * 10, b->dealsLeft(), std::size_t(atoll(a[1])));
        std::cout << id << " support rule: " << (r.lost ? "POSITION LOST" : r.limit ? "over limit" : "no proof") << " states " << r.states << std::endl;
        for (int t = 0; t < atoi(a[3]); ++t) {
            SolverConfig cfg; cfg.algorithm = "beam"; cfg.beam.width = atoi(a[2]); cfg.beam.noise = t ? 20 << (t % 5) : 0; cfg.beam.seed = std::uint64_t(t); cfg.beam.endPatience = 400; cfg.beam.endDepth = 1500; Limits lim; lim.seconds = 60;
            const auto s = solve(b->position(), cfg, lim);
            if (s.status == Status::SOLVED) { auto full = line; full.insert(full.end(), s.solution.begin(), s.solution.end()); std::cout << id << " WON " << verifySolution(d, movesText(full)).ok << " noise " << cfg.beam.noise << "\nLINE " << id.substr(0, id.find('#')) << ' ' << movesText(full) << std::endl; break; }
            std::cout << id << " try " << t << " noise " << cfg.beam.noise << " best runs " << s.stats.bestDone << " most empty " << s.stats.maxEmpty << " hidden " << s.stats.leastHidden << " expanded " << s.stats.expanded << std::endl;
        }
    }
}
