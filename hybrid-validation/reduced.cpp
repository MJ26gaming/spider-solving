// Exhaustive three-column support check, independent of the ten-column codec.
#include "spider/support.hpp"
#include "spider/reference.hpp"
#include <iostream>
#include <map>
#include <set>
using namespace spider;
int main() {
    std::vector<Card> cards{1,2,3,17,18,19};
    std::map<std::string,bool> reject;
    unsigned games=0,wins=0,cuts=0,visits=0;
    do {
        for(int mode=0;mode<3;++mode) {
            Position p;
            p.partial=true;
            p.columns.resize(3);
            p.hidden.assign(3,mode==1);
            for(int i=0;i<3;++i) {
                p.columns[i].push_back(cards[i]);
                if(mode==2) p.stock.push_back(cards[i+3]);
                else p.columns[i].push_back(cards[i+3]);
            }
            Rules rules{3,2};
            auto truth=enumerateReachable(p,rules,100000);
            if(!truth.complete) return 2;
            std::vector<Position> todo{p};
            std::set<std::string> seen;
            bool win=false;
            while(!todo.empty()) {
                auto q=todo.back(); todo.pop_back();
                std::sort(q.completed.begin(),q.completed.end());
                auto key=q.text();
                if(!seen.insert(key).second) continue;
                ++visits;
                ReferenceGame game(q,rules);
                if(game.won()) {win=true; continue;}
                if(!reject.count(key)) {
                    const Card* col[3]; int len[3]; uint8_t hidden[3];
                    for(int j=0;j<3;++j) {
                        col[j]=q.columns[j].data(); len[j]=q.columns[j].size(); hidden[j]=q.hidden[j];
                    }
                    auto r=supportProof<3,3>(col,len,q.stock.data(),q.stock.size()/3,1500,hidden);
                    reject[key]=r.lost && !r.limit;
                    if(reject[key]) {
                        auto sub=enumerateReachable(q,rules,100000);
                        if(!sub.complete || sub.winnable) { std::cerr<<"bad rejection "<<key<<'\n'; return 3; }
                        ++cuts;
                    }
                }
                if(reject.at(key)) continue;
                for(auto m:game.legalMoves()) {
                    game.apply(m); todo.push_back(game.position()); game.undo();
                }
            }
            if(win!=truth.winnable) {std::cerr<<p.text()<<'\n'; return 4;}
            ++games; wins+=win;
        }
    } while(std::next_permutation(cards.begin(),cards.end()));
    std::cout<<"games "<<games<<" wins "<<wins<<" visits "<<visits<<" distinct cuts "<<cuts<<'\n';
    return games!=2160 || !cuts || !wins || wins==games;
}
