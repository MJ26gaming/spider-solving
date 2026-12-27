#include "spider/reference.hpp"
#include <algorithm>
#include <unordered_set>
namespace spider {
ReferenceGame::ReferenceGame(Position p, Rules r) : pos_(std::move(p)), rules_(r) {
    if (pos_.columns.empty() || pos_.columns.size() > 10 || pos_.hidden.size() != pos_.columns.size() || pos_.stock.size() % pos_.columns.size())
        throw std::invalid_argument("malformed position");
    for (size_t c = 0; c < pos_.columns.size(); ++c)
        if (pos_.hidden[c] < 0 || (pos_.hidden[c] && pos_.hidden[c] >= int(pos_.columns[c].size())))
            throw std::invalid_argument("column has no face-up card");
    initialCensus_ = census();
}
bool ReferenceGame::isLegal(Move m) const {
    const int nc = int(pos_.columns.size());
    if (m.isDeal()) {
        if (pos_.stock.empty()) return false;
        return std::ranges::none_of(pos_.columns, [](auto& c) { return c.empty(); });
    }
    if (m.from >= nc || m.to >= nc || m.from == m.to || m.n < 1) return false;
    const auto& src = pos_.columns[m.from];
    const auto& dst = pos_.columns[m.to];
    const int start = int(src.size()) - m.n;
    if (start < pos_.hidden[m.from]) return false;  // also rejects too many cards
    for (size_t i = start + 1; i < src.size(); ++i)
        if (suitOf(src[i]) != suitOf(src[i - 1]) || rankOf(src[i]) != rankOf(src[i - 1]) - 1) return false;
    return dst.empty() || rankOf(dst.back()) == rankOf(src[start]) + 1;
}
std::vector<Move> ReferenceGame::legalMoves() const {
    std::vector<Move> v;
    const int nc = int(pos_.columns.size());
    for (int f = 0; f < nc; ++f)
        for (int t = 0; t < nc; ++t)
            for (int n = 1; n <= rules_.ranks; ++n) {
                Move m{std::uint8_t(f), std::uint8_t(t), std::uint8_t(n)};
                if (isLegal(m)) v.push_back(m);
            }
    if (isLegal(Move::deal())) v.push_back(Move::deal());
    return v;
}
void ReferenceGame::settle(int c) {
    auto& col = pos_.columns[c];
    const int start = int(col.size()) - rules_.ranks;
    if (start >= pos_.hidden[c]) {
        bool full = true;
        for (int i = 0; i < rules_.ranks; ++i)
            full = full && rankOf(col[start + i]) == rules_.ranks - i && suitOf(col[start + i]) == suitOf(col[start]);
        if (full) {
            pos_.completed.push_back(suitOf(col[start]));
            col.resize(start);
        }
    }
    if (!col.empty() && pos_.hidden[c] == int(col.size())) --pos_.hidden[c];
}
void ReferenceGame::apply(Move m) {
    if (!isLegal(m)) throw std::logic_error("illegal move " + moveText(m));
    history_.push_back(pos_);
    const int nc = int(pos_.columns.size());
    if (m.isDeal()) {
        for (int c = 0; c < nc; ++c) pos_.columns[c].push_back(pos_.stock[c]);
        pos_.stock.erase(pos_.stock.begin(), pos_.stock.begin() + nc);
        for (int c = 0; c < nc; ++c) settle(c);
        return;
    }
    auto& src = pos_.columns[m.from];
    auto& dst = pos_.columns[m.to];
    dst.insert(dst.end(), src.end() - m.n, src.end());
    src.resize(src.size() - m.n);
    settle(m.from);
    settle(m.to);
}
void ReferenceGame::undo() {
    if (history_.empty()) throw std::logic_error("nothing to undo");
    pos_ = std::move(history_.back());
    history_.pop_back();
}
std::map<int, int> ReferenceGame::census() const {
    std::map<int, int> n;
    for (auto& c : pos_.columns) for (Card k : c) ++n[k];
    for (Card k : pos_.stock) ++n[k];
    for (int s : pos_.completed) for (int r = 1; r <= rules_.ranks; ++r) ++n[makeCard(s, r)];
    return n;
}
void ReferenceGame::checkConservation() const {
    if (census() != initialCensus_) throw std::logic_error("card conservation violated");
}
ReachableCount enumerateReachable(const Position& p, Rules r, std::size_t maxStates) {
    // Removal order is irrelevant to the future, so keys sort the completed suits.
    auto key = [](Position q) { std::ranges::sort(q.completed); return q.text(); };
    ReachableCount out;
    std::unordered_set<std::string> seen{key(p)};
    std::vector<std::string> todo{key(p)};
    while (!todo.empty()) {
        ReferenceGame g(Position::parse(todo.back(), true), r);
        todo.pop_back();
        if (g.won()) out.winnable = true;
        for (Move m : g.legalMoves()) {
            g.apply(m);
            auto k = key(g.position());
            g.undo();
            if (seen.insert(k).second) {
                if (seen.size() > maxStates) { out.complete = false; out.states = seen.size(); return out; }
                todo.push_back(std::move(k));
            }
        }
    }
    out.states = seen.size();
    return out;
}
}  // namespace spider
