// pairscore < "id deck at move verdict prefix": present evaluation of the position after the move. Used to ask whether it ranks winning successors above proved losing ones of the same position.
#include <iostream>
#include <memory>
#include <sstream>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
using namespace spider;
int main() { const EvalTables w = expandWeights(defaultWeights()); auto b = std::make_unique<Board<>>(); for (std::string l; std::getline(std::cin, l);) { std::istringstream in(l); std::string id, deck, at, mv, v, rest; in >> id >> deck >> at >> mv >> v; std::getline(in, rest); const auto p = initialPosition(parseDeck(deck)); b->init(p.stock, w); b->load(p); Undo u; for (Move m : parseMoves(rest)) b->make(m, u); const int before = b->score(); b->make(parseMoves(mv)[0], u); std::cout << id << '\t' << at << '\t' << mv << '\t' << v << '\t' << before << '\t' << b->score() << '\n'; } }
