// Compile with -Icore/include -Ilaptop-enumerator/src -DINDEXED_SUPPORT=1
#define CHECK_REFERENCE
#include "spiderbm2.cpp"
#include "spider/reference.hpp"
#include "spider/deal.hpp"
#include <iostream>
#include <sstream>
static void observe(const State &) { std::abort(); }
int main() {
    std::string line, id, deck, moves;
    int wins=0;
    while (std::getline(std::cin,line)) {
        std::istringstream input(line);
        if (!(input >> id >> deck)) return 2;
        std::getline(input,moves);
        spider::ReferenceGame g(spider::initialPosition(spider::parseDeck(deck)));
        readDeck(deck.c_str());
        int step=0;
        for (auto m: spider::parseMoves(moves)) {
            const auto &p=g.position();
            State q{};
            q.stage=5-p.stock.size()/10;
            for (int u:p.completed) ++q.removed[u];
            for (int i=0;i<10;++i) {
                q.down[i]=p.hidden[i];
                for (auto c:p.columns[i]) q.c[i][q.n[i]++]=13*spider::suitOf(c)+spider::rankOf(c);
            }
            if (pruneExit(q)) { std::cerr << id << " rejected step " << step << '\n'; return 3; }
            g.apply(m);
            ++step;
        }
        g.checkConservation();
        if (!g.won()) { std::cerr << id << " incomplete\n"; return 4; }
        ++wins;
    }
    std::cout << "wins " << wins << " tested " << tested.load() << " limited " << limited.load()
              << " rejected " << rejected.load() << '\n';
    return !wins;
}
