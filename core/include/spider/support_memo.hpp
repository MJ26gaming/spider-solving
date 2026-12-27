// The support rule (support.hpp, with the order rule) for many positions of ONE deal, sharing verdicts between them.
// The verdict of an abstract state depends only on: the unmoved cards of every column and which of them are face down, the stock rows still to come, the unmoved stock cards, and the runs completed per suit. That is the key, kept in full;
// a table entry is used only if all of its bytes agree. With no stock left columns are interchangeable and are sorted. Forgetting entries is allowed, so a full shard is simply emptied.
// One extension over Support::run: the structural rule is used in every abstract state in which each column still has an unmoved card, also after completed runs. There it proves that no further event can happen, and runs are still missing.
#pragma once
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include "spider/board.hpp"
#include "spider/support.hpp"
namespace spider {
enum class Fate : char { LOST, OPEN, UNKNOWN };  // LOST is a proof; OPEN: the rule cannot exclude a win; UNKNOWN: over the budget
template <int NC, int NR>
class SupportMemo {
    using Rule = Support<NC, NR>; using S = typename Rule::S;
    struct Hash { std::size_t operator()(const std::string& s) const { return std::hash<std::string_view>{}(s); } };
    struct Shard { std::mutex mu; std::unordered_map<std::string, Fate, Hash> m; };
    std::unique_ptr<Shard[]> shard_{new Shard[256]}; std::size_t cap_;
    struct Query { Rule& rule; const Card* const* col; const std::uint8_t* hidden; int rows; int done[4]; long budget; };
    static std::string key(const Query& q, const S& s) {
        std::string part[NC]; std::string k; k.push_back(char(q.rows - s.stage));
        for (int u = 0; u < 4; ++u) k.push_back(char(q.done[u] + s.comp[u]));
        for (int c = 0; c < NC; ++c) { auto& p = part[c]; p.push_back(char(s.h[c])); p.push_back(char(std::min<int>(q.hidden[c], s.h[c]))); p.append(reinterpret_cast<const char*>(q.col[c]), s.h[c]); p.push_back(char(s.m[c])); }
        if (!q.rows) std::sort(part, part + NC); else k.push_back(char(100 + s.stage));  // the stage tells which rows the bits of m mean
        for (auto& p : part) k += p;
        return k;
    }
    Fate solve(Query& q, const S& s) {
        const std::string k = key(q, s); const std::size_t h = Hash{}(k); auto& sh = shard_[h >> 56];
        { std::lock_guard g(sh.mu); if (auto it = sh.m.find(k); it != sh.m.end()) return it->second; }
        if (--q.budget < 0) return Fate::UNKNOWN;
        std::vector<S> next; Fate f = Fate::LOST;
        if (!q.rule.quiet(s)) {
            if (q.rule.expand(s, [&](const S& x) { next.push_back(x); })) f = Fate::OPEN;
            else for (std::size_t i = next.size(); i-- > 0;) { const Fate r = solve(q, next[i]); if (r != Fate::LOST) { f = r; break; } }
        }
        if (f != Fate::UNKNOWN) { std::lock_guard g(sh.mu); if (sh.m.size() >= cap_) sh.m.clear(); sh.m.emplace(k, f); }
        return f;
    }
public:
    explicit SupportMemo(std::size_t entries) : cap_(entries / 256 + 1) {}
    std::size_t size() const { std::size_t n = 0; for (int i = 0; i < 256; ++i) n += shard_[i].m.size(); return n; }
    // kings: how many runs of each suit the whole game has. b must belong to the deal this object is used for.
    Fate operator()(const Board<NC, NR>& b, long budget, const int* kings) {
        const Card* col[NC]; int len[NC]; int left[4] = {}; const Card* stk = b.stock + b.dealt * NC; const int rows = b.dealsLeft();
        for (int c = 0; c < NC; ++c) { col[c] = b.card[c]; len[c] = b.len[c]; for (int i = 0; i < len[c]; ++i) left[suitOf(col[c][i])] += rankOf(col[c][i]) == NR; }
        for (int i = 0; i < rows * NC; ++i) left[suitOf(stk[i])] += rankOf(stk[i]) == NR;
        Rule rule(col, len, stk, rows, b.hidden); Query q{rule, col, b.hidden, rows, {}, budget}; for (int u = 0; u < 4; ++u) q.done[u] = kings[u] - left[u];
        return solve(q, rule.start());
    }
};
}  // namespace spider
