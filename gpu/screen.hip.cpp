// Streaming structural screen on the GPU: screen START COUNT [BATCH] [ORDER=0]. Deals come from xoshiro256** seeded per index, as in audit/scan2.cpp mode xo.
// Prints the index of every deal that is provably lost; the CPU programs must confirm each one.
#include <hip/hip_runtime.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "spider/stuck.hpp"
using namespace spider;
using u64 = unsigned long long;
#define CHECK(x) do { hipError_t e_ = (x); if (e_ != hipSuccess) { std::fprintf(stderr, "HIP error %s line %d\n", hipGetErrorString(e_), __LINE__); std::exit(3); } } while (0)
__device__ static inline u64 rot(u64 x, int k) { return x << k | x >> (64 - k); }
__global__ void screen(u64 start, unsigned* count, u64* out, unsigned cap, bool order) {
    const u64 index = start + u64(blockIdx.x) * blockDim.x + threadIdx.x;
    u64 s[4], z = index * 4 + 0x1234567887654321ull;
    for (int i = 0; i < 4; ++i) { u64 t = (z += 0x9e3779b97f4a7c15ull); t = (t ^ t >> 30) * 0xbf58476d1ce4e5b9ull; t = (t ^ t >> 27) * 0x94d049bb133111ebull; s[i] = t ^ t >> 31; }
    Card d[104];
    for (int i = 0; i < 104; ++i) d[i] = Card((i / 13 % 4) << 4 | (i % 13 + 1));
    for (int i = 103; i > 0; --i) {
        const u64 r = rot(s[1] * 5, 7) * 9, t = s[1] << 17;
        s[2] ^= s[0]; s[3] ^= s[1]; s[1] ^= s[2]; s[0] ^= s[3]; s[2] ^= t; s[3] = rot(s[3], 45);
        const int j = int(__umul64hi(r, u64(i + 1)));
        const Card c = d[i]; d[i] = d[j]; d[j] = c;
    }
    Card buf[10][6]; const Card* col[10]; int len[10] = {};
    for (int c = 0; c < 10; ++c) col[c] = buf[c];
    for (int n = 0; n < 54; ++n) buf[n % 10][len[n % 10]++] = d[n];
    std::uint8_t hidden[10]; for (int c = 0; c < 10; ++c) hidden[c] = std::uint8_t(len[c] - 1);
    if (provablyStuck<10, 13, 11>(col, len, d + 54, 5, nullptr, nullptr, order ? hidden : nullptr)) { const unsigned at = atomicAdd(count, 1u); if (at < cap) out[at] = index; }
}
int main(int argc, char** argv) {
    const u64 start = std::strtoull(argv[1], nullptr, 10), total = std::strtoull(argv[2], nullptr, 10), batch = (argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 1ull << 24) & ~255ull;
    if (total % 256) { std::fprintf(stderr, "COUNT must be a multiple of 256\n"); return 2; }
    const bool order = argc > 4 && std::atoi(argv[4]);  // 1: with the order rule
    unsigned* count; u64* out; constexpr unsigned CAP = 1 << 16;
    CHECK(hipMalloc((void**)&count, 4)); CHECK(hipMalloc((void**)&out, CAP * 8));
    const auto t0 = std::chrono::steady_clock::now();
    u64 found = 0; std::vector<u64> h(CAP);
    for (u64 k = 0; k < total; k += batch) {
        const u64 n = std::min(batch, total - k);
        CHECK(hipMemset(count, 0, 4));
        screen<<<dim3(unsigned(n / 256)), dim3(256)>>>(start + k, count, out, CAP, order);
        CHECK(hipGetLastError());
        unsigned c; CHECK(hipMemcpy(&c, count, 4, hipMemcpyDeviceToHost));
        if (c > CAP) { std::fprintf(stderr, "result buffer overflow\n"); return 4; }
        CHECK(hipMemcpy(h.data(), out, c * 8, hipMemcpyDeviceToHost));
        for (unsigned i = 0; i < c; ++i) std::printf("%llu\n", h[i]);
        found += c;
    }
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::fprintf(stderr, "n=%llu lost=%llu s=%.2f deals/s=%.3g\n", total, found, s, double(total) / s);
}
