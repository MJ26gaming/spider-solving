// Deliberately simple reference engine. Speed is irrelevant here; readability is not.
#pragma once
#include <map>
#include "spider/card.hpp"
namespace spider {
struct Rules { int ranks = 13; int sequencesToWin = 8; };  // reduced games shrink these

class ReferenceGame {
public:
    explicit ReferenceGame(Position p, Rules r = {});
    const Position& position() const { return pos_; }
    std::vector<Move> legalMoves() const;
    bool isLegal(Move) const;
    void apply(Move);  // throws std::logic_error if illegal
    void undo();
    bool won() const { return int(pos_.completed.size()) == rules_.sequencesToWin; }
    bool deadEnd() const { return !won() && legalMoves().empty(); }
    void checkConservation() const;  // throws if the card multiset changed
private:
    void settle(int column);  // remove a finished sequence, then expose the top card
    std::map<int, int> census() const;
    Position pos_;
    Rules rules_;
    std::vector<Position> history_;
    std::map<int, int> initialCensus_;
};
struct ReachableCount { std::size_t states = 0; bool winnable = false; bool complete = true; };
// Brute-force enumeration of every position reachable from p (reduced games, exhaustion proofs).
ReachableCount enumerateReachable(const Position& p, Rules r, std::size_t maxStates);
}  // namespace spider
