// eventmap MAXSTATES [LASTSTAGE=5] [ORDER=1] < "id deck": which first events (column c cleared at stage s, or a run completed) the support abstraction cannot exclude from the first position. Event states are recorded, not continued.
// Progress = cards that left + stock rows, so states are handled in layers. An event that is missing from a finished list is proven impossible as FIRST event.
#include <chrono>
#include <iostream>
#include <map>
#include <memory>
#include <unordered_set>
#include "spider/deal.hpp"
#include "spider/support.hpp"
using namespace spider;
using Rule = Support<10, 13>; using S = Rule::S; using K = unsigned __int128;
static K pack(const S& s) { K k = s.stage; for (int c = 0; c < 10; ++c) k = k << 8 | unsigned(s.h[c] | s.m[c] << 3); return k; }
static S unpack(K k) { S s; for (int c = 9; c >= 0; --c) { s.h[c] = std::uint8_t(k & 7); s.m[c] = std::uint8_t(k >> 3 & 31); k >>= 8; } s.stage = std::uint8_t(k); return s; }
struct H { std::size_t operator()(K k) const { std::uint64_t x = std::uint64_t(k) * 0x9E3779B97F4A7C15ull ^ std::uint64_t(k >> 64) * 0xC2B2AE3D27D4EB4Full; return x ^ x >> 31; } };
int main(int argc, char** a) { const int lastStage = argc > 2 ? atoi(a[2]) : 5;
    const std::size_t limit = std::size_t(atoll(a[1])); std::string id, d;
    while (std::cin >> id >> d) {
        const auto t0 = std::chrono::steady_clock::now(); const auto p = initialPosition(parseDeck(d)); const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) col[c] = p.columns[std::size_t(c)].data(), len[c] = int(p.columns[std::size_t(c)].size());
        std::uint8_t hid[10]; for (int c = 0; c < 10; ++c) hid[c] = std::uint8_t(p.hidden[std::size_t(c)]);
        Rule r(col, len, p.stock.data(), 5, argc > 3 && !atoi(a[3]) ? nullptr : hid); std::map<std::string, long> ev; std::vector<std::unordered_set<K, H>> layer(120); std::size_t n = 0, by[6] = {}; bool cut = false;
        const auto prog = [](const S& s) { int g = 11 * s.stage; for (int c = 0; c < 10; ++c) g -= s.h[c] + __builtin_popcount(s.m[c]); return g + 54; };
        layer[0].insert(pack(r.start())); n = 1;
        for (std::size_t g = 0; g < layer.size() && !cut; ++g) {
            for (K k : layer[g]) { const S s = unpack(k); ++by[s.stage];
                r.expand(s, [&](const S& x) {
                    if (x.stage > lastStage) return;
                    if (x.comp[0] | x.comp[1] | x.comp[2] | x.comp[3]) { ++ev["run@" + std::to_string(s.stage)]; return; }
                    for (int c = 0; c < 10; ++c) if (!x.h[c]) { ++ev["col" + std::to_string(c) + "@" + std::to_string(s.stage)]; return; }
                    n += layer[std::size_t(prog(x))].insert(pack(x)).second; });
                if (n > limit) { cut = true; break; } }
            std::unordered_set<K, H>().swap(layer[g]);
        }
        std::cout << id << (cut ? " INCOMPLETE" : " complete") << " states " << n << " by stage"; for (auto y : by) std::cout << ' ' << y; std::cout << " | first events not excluded:"; for (auto& [e, c] : ev) std::cout << ' ' << e << 'x' << c;
        std::cout << " s=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
    }
}
