// supportpos LIMIT THREADS [SAMPLE] < certificate-style file (tools/enumerate): the support rule on every position listed for the last stage. Counts lost / not excluded / over the limit.
#include <atomic>
#include <iostream>
#include <mutex>
#include <random>
#include <sstream>
#include <thread>
#include "spider/deal.hpp"
#include "spider/support.hpp"
using namespace spider;
int main(int argc, char** a) {
    const std::size_t lim = std::size_t(atoll(a[1])), sample = argc > 3 ? std::size_t(atoll(a[3])) : 0; std::vector<std::string> pos; std::string l, deck; int stage = 0;
    while (std::getline(std::cin, l)) { if (l.starts_with("deck ")) deck = l.substr(5); else if (l.starts_with("stage ")) { stage = l[6] - '0'; pos.clear(); } else if (l.find('/') != l.npos) pos.push_back(l); }
    const auto p0 = initialPosition(parseDeck(deck)); std::vector<Card> stock(p0.stock.begin() + stage * 10, p0.stock.end());
    if (sample && sample < pos.size()) { std::mt19937 g(1); std::shuffle(pos.begin(), pos.end(), g); pos.resize(sample); }
    std::atomic<std::size_t> next{0}, lost{0}, open{0}, over{0}, states{0}; std::mutex mu; std::vector<std::jthread> pool; std::string ex;
    for (int k = 0; k < atoi(a[2]); ++k) pool.emplace_back([&] { for (std::size_t i; (i = next++) < pos.size();) {
        std::vector<std::vector<Card>> c; std::stringstream in(pos[i]); for (std::string f; std::getline(in, f, '/');) { c.emplace_back(); for (std::size_t j = f.find('|') + 1; j + 1 < f.size(); j += 2) c.back().push_back(parseCard(f.substr(j, 2))); } c.resize(10);
        const Card* col[10]; int len[10]; for (int j = 0; j < 10; ++j) { col[j] = c[std::size_t(j)].data(); len[j] = int(c[std::size_t(j)].size()); }
        const auto r = supportProof<10, 13>(col, len, stock.data(), 5 - stage, lim); states += r.states; if (r.lost) ++lost; else if (r.limit) ++over; else { ++open; std::lock_guard g(mu); if (ex.empty()) ex = pos[i]; } } });
    pool.clear(); std::cout << "stage " << stage << " positions " << pos.size() << " lost " << lost << " open " << open << " over limit " << over << " mean states " << double(states) / double(std::max<std::size_t>(1, pos.size())) << "\n" << (ex.empty() ? "" : "open: " + ex + "\n");
}
