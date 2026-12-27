// h5cost < "id stage deck<TAB>solution": the sufficient condition for victory on known winning lines, with costs. One CSV row per line:
//  strict_*: first position satisfying the theorem as stated (stock used, all face up, every column one chain, one column empty); -1 if the line never does
//  greedy_*: first position from which the constructive program (Finisher::finish) completes the game
//  *_moves_left: moves the original line still needed there; *_cards: cards on the table; greedy_line: moves the construction needed; *_stage: stock rows dealt; after_row: moves since the last row
//  test_ns: time of the static test per position; try_ns: mean time of an unsuccessful finish() per position after the last row; build_ns: time of the successful construction
//  Every constructed line is replayed from the initial deal by the separate verifier; the program stops at the first invalid one.
#include <chrono>
#include <iostream>
#include <sstream>
#include "spider/deal.hpp"
#include "spider/finish.hpp"
#include "spider/verifier.hpp"
using namespace spider; using Clock = std::chrono::steady_clock;
static double ns(Clock::time_point a) { return std::chrono::duration<double, std::nano>(Clock::now() - a).count(); }
int main() {
    static const EvalTables none = expandWeights(Weights{}); volatile int sink = 0;
    std::cout << "stage,index,line,last_row_at,strict_at,strict_moves_left,strict_cards,greedy_at,greedy_moves_left,greedy_cards,greedy_line,greedy_hidden,greedy_runs,after_row,test_ns,try_ns,tries,build_ns\n";
    for (std::string l; std::getline(std::cin, l);) {
        const auto tab = l.find('\t'); std::istringstream h(l.substr(0, tab)); std::string id, st, d; h >> id >> st >> d; const auto line = parseMoves(l.substr(tab + 1)); const int L = int(line.size());
        const auto p = initialPosition(parseDeck(d)); auto b = std::make_unique<Board<>>(), c = std::make_unique<Board<>>(); b->init(p.stock, none); b->load(p); Undo u;
        int row = -1, sAt = -1, sCards = -1, gAt = -1, gCards = -1, gLine = -1, gHid = -1, gRuns = -1, tries = 0; double testT = 0, tryT = 0, buildT = 0; long tests = 0;
        for (int i = 0; i <= L; ++i) {
            int cards = 0; for (int k = 0; k < 10; ++k) cards += b->len[k];
            { std::vector<Move> m; Finisher f(*b, m); const auto t = Clock::now(); int n = 0; for (int r = 0; r < 50; ++r) n += f.ready(); testT += ns(t); tests += 50; sink = sink + n; if (n && cards && sAt < 0) sAt = i, sCards = cards; }
            if (!b->dealsLeft() && row < 0) row = i;
            if (!b->dealsLeft() && gAt < 0) {
                *c = *b; std::vector<Move> m; m.reserve(400); Finisher f(*c, m); const auto t = Clock::now(); const bool ok = f.finish(); const double q = ns(t);
                if (ok) {
                    gAt = i; gCards = cards; gLine = int(m.size()); gHid = b->hiddenTotal(); gRuns = b->done; buildT = q;
                    std::vector<Move> all(line.begin(), line.begin() + i); all.insert(all.end(), m.begin(), m.end()); if (!verifySolution(d, movesText(all)).ok) { std::cerr << "INVALID " << id << '\n'; return 1; }
                } else ++tries, tryT += q;
            }
            if (i < L) b->make(line[std::size_t(i)], u);
        }
        std::cout << st << ',' << id << ',' << L << ',' << row << ',' << sAt << ',' << (sAt < 0 ? -1 : L - sAt) << ',' << sCards << ',' << gAt << ',' << (gAt < 0 ? -1 : L - gAt) << ',' << gCards << ',' << gLine << ',' << gHid << ',' << gRuns << ',' << (gAt < 0 ? -1 : gAt - row)
                  << ',' << testT / double(tests) << ',' << (tries ? tryT / tries : 0) << ',' << tries << ',' << buildT << '\n';
    }
}
