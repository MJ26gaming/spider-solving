#include <stdexcept>
#include "spider/card.hpp"
#include <algorithm>
#include <sstream>
namespace spider {
static constexpr std::string_view kCount = "0123456789abcd";
std::string moveText(Move m) {
    if (m.isDeal()) return "D";
    return {char(48 + m.from), char(48 + m.to), m.n < kCount.size() ? kCount[m.n] : char(63)};
}
std::string movesText(const std::vector<Move>& v) {
    std::string s;
    for (auto m : v) { if (!s.empty()) s += ' '; s += moveText(m); }
    return s;
}
std::vector<Move> parseMoves(std::string_view sv) {
    std::istringstream in{std::string(sv)};
    std::vector<Move> v;
    for (std::string t; in >> t;) {
        if (t == "D") { v.push_back(Move::deal()); continue; }
        auto n = t.size() == 3 ? kCount.find(t[2]) : std::string_view::npos;
        if (n == std::string_view::npos || n == 0 || t[0] < '0' || t[0] > '9' || t[1] < '0' || t[1] > '9')
            throw std::invalid_argument("bad move '" + t + "'");
        v.push_back({std::uint8_t(t[0] - '0'), std::uint8_t(t[1] - '0'), std::uint8_t(n)});
    }
    return v;
}
static std::vector<Card> cards(std::string_view s) {
    if (s.size() % 2) throw std::invalid_argument("odd card text");
    std::vector<Card> v;
    for (size_t i = 0; i < s.size(); i += 2) v.push_back(parseCard(s.substr(i, 2)));
    return v;
}
std::string Position::text() const {
    std::string s;
    for (size_t c = 0; c < columns.size(); ++c) {
        if (c) s += '/';
        for (size_t i = 0; i <= columns[c].size(); ++i) {
            if (int(i) == hidden[c]) s += '|';
            if (i < columns[c].size()) s += cardText(columns[c][i]);
        }
    }
    s += ' ';
    if (stock.empty()) s += '-';
    for (Card c : stock) s += cardText(c);
    s += ' ';
    if (completed.empty()) s += '-';
    for (int u : completed) s += kSuits[u];
    return s;
}
void Position::conserve(const char* where) const {
    std::size_t n = stock.size() + 13 * completed.size();
    for (auto& c : columns) n += c.size();
    if (!partial && n != 104) throw std::logic_error(std::string(where) + ": cards not conserved, " + std::to_string(n) + " instead of 104");
    if (!partial) census(where);
}
void Position::census(const char* where) const {
    int n[64] = {};
    for (auto& c : columns) for (Card k : c) ++n[k & 63];
    for (Card k : stock) ++n[k & 63];
    for (int u : completed) for (int r = 1; r <= 13; ++r) ++n[makeCard(u, r) & 63];
    for (int u = 0; u < 4; ++u) for (int r = 1; r <= 13; ++r) if (n[makeCard(u, r) & 63] != 2)
        throw std::logic_error(std::string(where) + ": " + cardText(makeCard(u, r)) + " occurs " + std::to_string(n[makeCard(u, r) & 63]) + " times instead of 2");
}
Position Position::parse(std::string_view sv, bool partial) {
    std::istringstream in{std::string(sv)};
    std::string t, st, co;
    if (!(in >> t >> st >> co)) throw std::invalid_argument("position needs three fields");
    Position p;
    std::string col;
    std::istringstream ts(t + "/");
    while (std::getline(ts, col, '/')) {
        auto bar = col.find('|');
        if (bar == std::string::npos) throw std::invalid_argument("column lacks '|'");
        auto h = cards(std::string_view(col).substr(0, bar)), f = cards(std::string_view(col).substr(bar + 1));
        p.hidden.push_back(int(h.size()));
        h.insert(h.end(), f.begin(), f.end());
        p.columns.push_back(std::move(h));
    }
    if (st != "-") p.stock = cards(st);
    if (co != "-") for (char ch : co) {
        auto u = kSuits.find(ch);
        if (u == std::string_view::npos) throw std::invalid_argument("bad suit");
        p.completed.push_back(int(u));
    }
    p.partial = partial; p.conserve("Position::parse");
    return p;
}
std::string Position::dump() const {
    std::ostringstream o;
    size_t h = 0;
    for (auto& c : columns) h = std::max(h, c.size());
    for (size_t c = 0; c < columns.size(); ++c) o << "  " << c << "  ";
    o << '\n';
    for (size_t i = 0; i < h; ++i) {
        for (size_t c = 0; c < columns.size(); ++c) {
            if (i >= columns[c].size()) o << "     ";
            else if (int(i) < hidden[c]) o << '[' << cardText(columns[c][i]) << "] ";
            else o << ' ' << cardText(columns[c][i]) << "  ";
        }
        o << '\n';
    }
    o << "stock deals left: " << (columns.empty() ? 0 : stock.size() / columns.size()) << "  completed: " << completed.size() << '\n';
    return o.str();
}
}  // namespace spider
