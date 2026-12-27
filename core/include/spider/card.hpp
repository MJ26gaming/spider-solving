// Card encoding shared by the engines: low nibble rank (1=A..13=K), bits 4-5 suit.
#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace spider {
using Card = std::uint8_t;
inline constexpr std::string_view kRanks = "?A23456789TJQK";
inline constexpr std::string_view kSuits = "CDHS";
constexpr int rankOf(Card c) { return c & 15; }
constexpr int suitOf(Card c) { return c >> 4; }
constexpr Card makeCard(int suit, int rank) { return Card(suit << 4 | rank); }
inline std::string cardText(Card c) { return {kRanks[rankOf(c)], kSuits[suitOf(c)]}; }
inline Card parseCard(std::string_view s) {
    if (s.size() < 2) throw std::invalid_argument("short card");
    auto r = kRanks.find(s[0]), u = kSuits.find(s[1]);
    if (r == std::string_view::npos || r == 0 || u == std::string_view::npos)
        throw std::invalid_argument("bad card '" + std::string(s.substr(0, 2)) + "'");
    return makeCard(int(u), int(r));
}

// A move: n cards from column `from` to column `to`; from==15 denotes a stock deal.
struct Move {
    std::uint8_t from = 15, to = 0, n = 0;
    static Move deal() { return {}; }
    bool isDeal() const { return from == 15; }
    std::uint16_t pack() const { return std::uint16_t(from << 8 | to << 4 | n); }
    static Move unpack(std::uint16_t v) { return {std::uint8_t(v >> 8), std::uint8_t(v >> 4 & 15), std::uint8_t(v & 15)}; }
    bool operator==(const Move&) const = default;
};
// Text: "D" or three characters <from 0-9><to 0-9><count 1-9a-d>, space separated.
std::string moveText(Move);
std::string movesText(const std::vector<Move>&);
std::vector<Move> parseMoves(std::string_view);

// Plain-data description of any position (used for import/export between engines).
// Cards run bottom to top. stock is in dealing order: stock[0] goes to column 0.
struct Position {
    std::vector<std::vector<Card>> columns;
    std::vector<int> hidden;
    std::vector<Card> stock;
    std::vector<int> completed;  // suit of each removed sequence, in removal order
    bool partial = false;        // set only for hand-made boards that are not two full decks; everything else must satisfy conserve()
    // Card conservation: tableau + stock + 13 * completed runs == 104. Throws std::logic_error. Checked wherever a position enters or leaves a Board or a search.
    void conserve(const char* where) const;
    // Stronger, for full decks: for every suit and rank, tableau + stock + completed runs of the suit == 2. Finds substituted or duplicated cards that leave the total right. Called by conserve().
    void census(const char* where) const;
    // "<hidden>|<faceup>/.../ <stock or -> <completed suits or ->"
    std::string text() const;
    static Position parse(std::string_view, bool partial = false);
    std::string dump() const;  // human-readable board
    bool operator==(const Position&) const = default;
};
}  // namespace spider
