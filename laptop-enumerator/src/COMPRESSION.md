# Compressibility of class bit sets, and the paged engine

2026-12-27, deal 5740341719, layer 1011. Data: `compress.cpp` → `compress_results.txt` (eight classes of 1.1 to 33 million
configurations, waiting and reached sets), `cache_results.txt`. **No large class has been measured**; they are too costly
while the enumeration runs.

## What compresses

Reached sets, 4 KiB pages, zstd level 1:

| Breaks | Configurations | Occupancy | Dense pages | zstd | Ratio | Per-page entropy bound | Same fill, random positions |
|---|---|---|---|---|---|---|---|
| 29 | 4.5 M | 6.7% | 500 KB | 11.5 KB | 43 | 167 KB | 198 KB |
| 29 | 13.1 M | 25.8% | 1.59 MB | 57 KB | 28 | 1.17 MB | 1.23 MB |
| 29 | 22.9 M | 6.2% | 1.57 MB | 27 KB | 57 | 702 KB | 804 KB |
| 29 | 29.9 M | 30.7% | 3.20 MB | 64 KB | 50 | 2.76 MB | 2.84 MB |
| 28 | 32.7 M | 4.7% | 3.56 MB | 74 KB | 48 | 992 KB | 1.30 MB |

- **Structure, not sparsity.** The "entropy bound" is the best possible for bits set independently at the page's density.
  zstd beats it 12 to 40 times here. With the same number of bits at random positions it gets nothing of this.
- **Waiting sets** (entries) compress much the same as reached sets.
- **Page size:** 512 B pages about double the compressed size of 4 KiB pages; 32 KiB pages about halve it. The engine keeps
  4 KiB, which keeps the checkpoint format and cheap random access.
- **Index order** (all orders checked to be bijections): the current layout-major order is near the best. Suit-major is 2 to
  8 times worse on the larger classes. Reversing the ranks helps one class 2.3 times and hurts others. Not changed.

## Paged store (`pagestore.h`)

A page is empty, sparse (sorted offsets, up to 1024), dense, packed (zstd) or full. Dense pages form a cache with a byte
budget; a clock hand packs pages not touched recently; a touched packed page is unpacked. Reached and waiting sets have
separate pools and budgets. A page is read or changed only under its own lock.

Cost on real classes: pack 2.5 to 9 µs, unpack 1 to 3 µs. A 4.5 million class closes in 2.45 s with an ample cache and
3.14 s with 16 KiB per set (164,000 packs).

**Unknown, and decisive:** whether a large class keeps touching all its pages. If it does, a small cache thrashes and
compression buys checkpoint and cold memory but not working memory. To be measured on the 678 million class once the
enumeration has stopped.

## `spiderbm2`

The engine of `engine/` with this store. Same checkpoint format, ledger and audit; either engine can continue the other's
checkpoint (tested on the small validation case in both directions).

Limits in GiB, by environment: `SPBM_REACHED_GIB` 6, `SPBM_WAITING_GIB` 2 (dense caches), `SPBM_SOURCE_GIB` 8,
`SPBM_DEST_GIB` 6, `SPBM_MAX_GIB` 20 (stop, resumably, if bit pages exceed it). `SPBM_STATS=file` records per large class:
rank, configurations, entries, positions, seconds, peak bytes of each pool, packs, unpacks, destination classes. The page
limits do not count page tables, maps or threads; keep a cgroup limit as well.

## Tests so far

| Test | Result |
|---|---|
| Page store against a reference set, budgets of 0, 3 and 6 pages; 4 threads | passed |
| Same under ThreadSanitizer | no warnings |
| Small validation case (234,517 positions), ample and zero caches | exact totals, audit passed |
| Forced crash at each of the five commit points | exact totals after resume |
| Start with one engine, finish with the other, both ways | exact totals |
| x86 build with unsigned `char` | exact totals |
| ARM64 compile with the Android NDK's clang | compiles; **not run**, and **GCC 11.5 / 13 not tried** |

Deferred until the enumeration stops: the 12,371,201 validation case, random kills, stop by signal, many threads, large
classes, memory and throughput.

## Portability

No intrinsics or assembly; `__builtin_ctzll` and `__builtin_popcountll` only. Both targets are little-endian, which the
record, segment and page formats assume. Unaligned fields are read with `memcpy`. `char` is unsigned on ARM64: card strings
are compared through `std::string` (unsigned on both) and hex keys are built from `unsigned char`. Atomics default to
sequential consistency; the page lock is acquire/release. A 64 KiB kernel page size would change memory use, not results.
`-march=native` is valid for GCC on ARM64.
