// Exercise the actual bitmap engine's successor generation before any filtering.
#define CHECK_REFERENCE
#include "../src/spiderbm2.cpp"
#include "spider/reference.hpp"
#include <random>

static std::multiset<std::string> actual;
static void observe(const State &q) {
    spider::Position p;
    auto card = [](int c) { return spider::makeCard(suitOf(c), rankOf(c)+1); };
    for (int i=0; i<10; ++i) {
        p.columns.emplace_back();
        p.hidden.push_back(q.down[i]);
        for (int j=0; j<q.n[i]; ++j) p.columns.back().push_back(card(q.c[i][j]));
    }
    for (int r=q.stage; r<5; ++r) for (auto c : stockRow[r]) p.stock.push_back(card(c));
    for (int u=0; u<4; ++u) p.completed.insert(p.completed.end(),q.removed[u],u);
    p.census("bitmap successor");
    actual.insert(p.text());
}

int main(int argc,char **argv) {
    if (argc!=2) return 2;
    readDeck(argv[1]);
    spider::Position start;
    start.columns.resize(10);
    for (int i=0; i<104; ++i) {
        auto c=spider::parseCard(std::string_view(argv[1]+2*i,2));
        (i<54 ? start.columns[i%10] : start.stock).push_back(c);
    }
    for (auto &col:start.columns) start.hidden.push_back(col.size()-1);
    start.census("deck");
    std::mt19937 rng(574034);
    int stages[6]={}, edges=0;
    auto check=[&](const spider::Position &p) {
        State q{};
        q.stage=5-p.stock.size()/10;
        ++stages[q.stage];
        for (int u:p.completed) ++q.removed[u];
        for (int i=0;i<10;++i) {
            q.down[i]=p.hidden[i];
            for (auto c:p.columns[i]) q.c[i][q.n[i]++]=13*spider::suitOf(c)+spider::rankOf(c);
        }
        actual.clear();
        Class dummy;
        Tally st;
        expand(dummy,q,st);
        spider::ReferenceGame g(p);
        auto moves=g.legalMoves();
        std::multiset<std::string> expected;
        for (auto m:moves) {
            g.apply(m);
            auto child=g.position();
            std::sort(child.completed.begin(),child.completed.end());
            expected.insert(child.text());
            g.undo();
            ++edges;
        }
        if (expected!=actual) FATAL(12,"successor mismatch at %s",p.text().c_str());
        return moves;
    };
    for (int trial=0;trial<32;++trial) {
        spider::ReferenceGame g(start);
        for (int step=0;step<80;++step) {
            auto moves=check(g.position());
            if (moves.empty()) break;
            if (!trial && g.isLegal(spider::Move::deal())) g.apply(spider::Move::deal());
            else g.apply(moves[rng()%moves.size()]);
        }
    }
    check(spider::Position::parse("|KCQCJCTC9C8C7C6C5C4C3C2C/|AC/|/|/|/|/|/|/|/| - CDDHHSS"));
    for (int n:stages) { if (!n) return 12; printf("%d ",n); }
    printf("stage visits, %d matching transitions\n",edges);
}
