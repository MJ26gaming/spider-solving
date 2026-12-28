// startinfo < "id deck moves": one line of features and the full board for every starting line of a beam (docs: reports/early-starts/README.md).
// Columns of the output, tab separated: id, moves played, rows dealt, evaluation, face-down cards, empty columns, runs, suited neighbours, other descending neighbours (both face up), legal moves other than dealing, distinct ranks of last cards, last cards, face-down cards per column, hash of the canonical position, board.
// Board: columns bottom first, separated by '|'; a column with h face-down cards starts with "h:".
#include <iostream>
#include <memory>
#include <set>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
using namespace spider;
static std::uint64_t key(const Packed& s) { std::uint64_t h = 14695981039346656037ull; for (std::size_t i = 0; i < sizeof s; ++i) h = (h ^ reinterpret_cast<const unsigned char*>(&s)[i]) * 1099511628211ull; return h; }
int main() {
    const EvalTables w = expandWeights(defaultWeights()); std::string id, deck, line; Move mv[Board<>::kMaxMoves + 1];
    std::cout << "id\tmoves\trows\tscore\tface_down\tempty\truns\tsuited\tdescending\tlegal\ttop_ranks\ttops\thidden\thash\tboard\n";
    while (std::cin >> id >> deck >> line) {
        for (char& c : line) if (c == ',') c = ' ';
        const auto p = initialPosition(parseDeck(deck)); auto b = std::make_unique<Board<>>(); b->init(p.stock, w); b->load(p); Undo u; const auto l = parseMoves(line); for (auto m : l) b->make(m, u);
        int down = 0, empty = 0, suited = 0, desc = 0; std::set<int> ranks; std::string tops, hid, text;
        for (int c = 0; c < 10; ++c) {
            down += b->hidden[c]; empty += !b->len[c]; hid += (c ? "," : "") + std::to_string(int(b->hidden[c])); text += (c ? "|" : "") + std::to_string(int(b->hidden[c])) + ":";
            for (int i = 0; i < b->len[c]; ++i) { const Card x = b->card[c][i]; text += cardText(x); if (i > b->hidden[c]) { const Card y = b->card[c][i - 1]; if (rankOf(y) == rankOf(x) + 1) ++(suitOf(x) == suitOf(y) ? suited : desc); } }
            if (b->len[c]) { const Card x = b->card[c][b->len[c] - 1]; ranks.insert(rankOf(x)); tops += cardText(x); } else tops += "--";
        }
        Packed s; b->saveCanonical(s); std::cout << id << '\t' << l.size() << '\t' << int(b->dealt) << '\t' << b->score() << '\t' << down << '\t' << empty << '\t' << int(b->done) << '\t' << suited << '\t' << desc << '\t' << b->moves(mv, true) << '\t' << ranks.size() << '\t' << tops << '\t' << hid << '\t' << std::hex << key(s) << std::dec << '\t' << text << '\n';
    }
}
