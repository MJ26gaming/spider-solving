"""Independent regeneration of deals of the fast screening stream (xoshiro256** seeded by SplitMix64, Fisher-Yates with multiply-shift). python -m spiderlab.xostream INDEX..."""
import sys

M = 2**64 - 1


def deck(index):
    z, s = (index * 4 + 0x1234567887654321) & M, []
    for _ in range(4):
        z = (z + 0x9E3779B97F4A7C15) & M
        t = ((z ^ z >> 30) * 0xBF58476D1CE4E5B9) & M
        t = ((t ^ t >> 27) * 0x94D049BB133111EB) & M
        s.append(t ^ t >> 31)

    def rot(x, k):
        return (x << k | x >> (64 - k)) & M

    d = ["A23456789TJQK"[i % 13] + "CDHS"[i // 13 % 4] for i in range(104)]
    for i in range(103, 0, -1):
        r, t = (rot(s[1] * 5 & M, 7) * 9) & M, (s[1] << 17) & M
        s[2] ^= s[0]
        s[3] ^= s[1]
        s[1] ^= s[2]
        s[0] ^= s[3]
        s[2] ^= t
        s[3] = rot(s[3], 45)
        j = r * (i + 1) >> 64
        d[i], d[j] = d[j], d[i]
    return "".join(d)


if __name__ == "__main__":
    for i in sys.argv[1:]:
        print(i, deck(int(i)))
