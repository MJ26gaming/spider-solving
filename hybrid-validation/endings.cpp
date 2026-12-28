// Use real codec and paged engine on small, full-deck late positions.
#include "codec.h"
#define main bitmap_main
#include "spiderbm2.cpp"
#undef main
#include "spider/reference.hpp"
#include <random>
#include <iostream>
int main(int argc,char **argv) {
    if(argc!=3) return 2;
    int seed=std::stoi(argv[1]);
    spider::Position p;
    p.columns.resize(10); p.hidden.resize(10);
    p.completed={1,1,2,2,3,3};
    if(!seed) {
        p.completed.push_back(0);
        for(int i=13;i>=2;--i) p.columns[0].push_back(i);
        p.columns[1].push_back(1);
        spider::ReferenceGame g(p); g.apply({1,0,1});
        if(!g.won()) return 3;
    } else {
        std::vector<spider::Card> deck;
        for(int i=0;i<26;++i) deck.push_back(1+i%13);
        std::mt19937 rng(seed);
        if(seed>100) {
            // Force exactly one first move, 2 onto the sole exposed 3.
            // The exposed card underneath is another odd rank.
            std::vector<spider::Card> top{2,3,5,5,7,7,9,9,11,13};
            for(auto c:top) deck.erase(std::find(deck.begin(),deck.end(),c));
            auto flip=seed%2 ? 11 : 13;
            deck.erase(std::find(deck.begin(),deck.end(),flip));
            std::shuffle(deck.begin(),deck.end(),rng);
            deck.insert(deck.begin()+10,flip);
            deck.insert(deck.end(),top.begin()+6,top.end());
            deck.insert(deck.end(),top.begin(),top.begin()+6);
        } else std::shuffle(deck.begin(),deck.end(),rng);
        for(int i=0;i<26;++i) p.columns[i%10].push_back(deck[i]);
        for(int i=0;i<10;++i) p.hidden[i]=p.columns[i].size()-1;
        auto truth=spider::enumerateReachable(p,{},300);
        if(!truth.complete) return 42;
        if(truth.winnable || (seed>100 && truth.states!=2)) return 4;
        std::cout<<"reference states "<<truth.states<<std::endl;
    }
    p.census("endgame");
    State q{}; q.stage=5;
    for(int u:p.completed) ++q.removed[u];
    for(int i=0;i<10;++i) {
        origDown[i]=q.down[i]=p.hidden[i];
        for(auto c:p.columns[i]) q.c[i][q.n[i]++]=c;
        memcpy(orig[i],q.c[i],q.down[i]);
    }
    dirPath=argv[2];
    identity="I validation-ending "+std::to_string(seed);
    if (!getenv("RESUME_ENDING")) {
        auto c=destClass(q); c->seen.set(c->codec->rank(q)); newDir({});
    }
    if (auto point=getenv("ENDGAME_CRASH")) setenv("CRASH_AT",point,1);
    if(run(2,60)) return 5;
    auto result=recover();
    if(!result.done || !result.waiting.empty() || bool(result.total.wins)!=(seed==0)) return 6;
    return 0;
}
