#include "spider/deal.hpp"
#include <bit>
#include <utility>
namespace spider {
std::array<std::uint8_t, 32> sha256(std::string_view msg) {
    static constexpr std::uint32_t K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    std::uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    std::string m(msg);
    const std::uint64_t bits = msg.size() * 8;
    m += char(0x80);
    while (m.size() % 64 != 56) m += char(0);
    for (int i = 7; i >= 0; --i) m += char(bits >> (8 * i));
    using std::rotr;
    for (size_t off = 0; off < m.size(); off += 64) {
        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            auto b = [&](int k) { return std::uint32_t(std::uint8_t(m[off + 4 * i + k])); };
            w[i] = b(0) << 24 | b(1) << 16 | b(2) << 8 | b(3);
        }
        for (int i = 16; i < 64; ++i) {
            auto s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            auto s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        auto [a, b, c, d, e, f, g, k] = h;
        for (int i = 0; i < 64; ++i) {
            auto t1 = k + (rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
            auto t2 = (rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            k = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += k;
    }
    std::array<std::uint8_t, 32> out;
    for (int i = 0; i < 32; ++i) out[i] = std::uint8_t(h[i / 4] >> (24 - 8 * (i % 4)));
    return out;
}

Deck generateDeck(std::string_view dataset, std::uint64_t index) {
    const std::string prefix = "spider-research/" + std::string(kGeneratorVersion) + "/" + std::string(dataset) + "/" + std::to_string(index) + "/";
    std::uint64_t block = 0;
    std::array<std::uint8_t, 32> buf{};
    int pos = 32;
    auto next = [&] {
        if (pos == 32) { buf = sha256(prefix + std::to_string(block++)); pos = 0; }
        std::uint64_t v = 0;
        for (int i = 0; i < 8; ++i) v = v << 8 | buf[pos++];
        return v;
    };
    Deck d;
    for (int i = 0; i < 104; ++i) d[i] = makeCard(i / 13 % 4, i % 13 + 1);
    for (int i = 103; i > 0; --i) {
        const std::uint64_t n = i + 1;
        const std::uint64_t rem = (0 - n) % n;  // 2^64 mod n
        std::uint64_t x;
        do x = next(); while (rem && x >= 0 - rem);  // accept x < 2^64 - rem
        std::swap(d[i], d[x % n]);
    }
    return d;
}

Deck plspiderDeck(std::uint32_t game) {
    static constexpr int suitMap[4] = {0, 3, 2, 1};  // plspider suit order: clubs, spades, hearts, diamonds
    Deck s;
    for (int i = 0; i < 104; ++i) s[i] = makeCard(suitMap[i / 13 % 4], i % 13 + 1);
    std::uint32_t seed = game;
    for (int i = 103; i >= 0; --i) {
        seed = (seed * 214013u + 2531011u) & 0x7fffffffu;
        std::swap(s[(seed >> 16) % std::uint32_t(i + 1)], s[i]);
    }
    // plspider deals from the end; its six-card columns are 0,3,6,9. Relabel those as 0..3.
    static constexpr int colMap[10] = {0, 4, 5, 1, 6, 7, 2, 8, 9, 3};
    std::array<std::vector<Card>, 10> col;
    int p = 103;
    for (int r = 0; r < 4; ++r) for (int c = 0; c < 10; ++c) col[colMap[c]].push_back(s[p--]);
    for (int c = 0; c < 10; c += 3) col[colMap[c]].push_back(s[p--]);
    for (int c = 0; c < 10; ++c) col[colMap[c]].push_back(s[p--]);
    Deck d;
    for (int i = 0; i < 54; ++i) d[i] = col[i % 10][i / 10];
    for (int k = 0; k < 5; ++k) for (int c = 0; c < 10; ++c) d[54 + 10 * k + colMap[c]] = s[p--];
    return d;
}

std::string deckText(const Deck& d) {
    std::string s;
    for (Card c : d) s += cardText(c);
    return s;
}
Deck parseDeck(std::string_view s) {
    if (s.size() != 208) throw std::invalid_argument("deck text must be 208 characters");
    Deck d;
    int count[64] = {};
    for (int i = 0; i < 104; ++i) {
        d[i] = parseCard(s.substr(2 * i, 2));
        if (++count[d[i]] > 2) throw std::invalid_argument("more than two of " + cardText(d[i]));
    }
    return d;
}
Position initialPosition(const Deck& d) {
    Position p;
    p.columns.resize(10);
    for (int i = 0; i < 54; ++i) p.columns[i % 10].push_back(d[i]);
    for (auto& c : p.columns) p.hidden.push_back(int(c.size()) - 1);
    p.stock.assign(d.begin() + 54, d.end());
    return p;
}
}  // namespace spider
