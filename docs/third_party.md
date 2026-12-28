# Third-party material and licences

The development record reports no bundled third-party implementation, dataset or research paper. The project includes the applicable licence texts. See [licensing and attribution](licensing.md) for the terms of each type of original work.

## Dependencies, none of them bundled

| Component | Licence | Needed for |
|---|---|---|
| C++ compiler and standard library (GCC or Clang) | GPL-3.0 with runtime exception; Apache-2.0 with LLVM exception | build |
| CMake, Ninja | BSD-3-Clause; Apache-2.0 | build |
| GoogleTest | BSD-3-Clause | C++ tests, optional |
| Python 3, SQLite | PSF-2.0; public domain | experiments and checkers |
| NumPy | BSD-3-Clause and others | tuning, optional |
| SciPy | BSD-3-Clause | comparison of studies, optional |
| Matplotlib | Matplotlib licence (PSF-based) | figures, optional |
| AMD HIP / ROCm | mostly MIT, some parts under other terms | GPU programs, optional |

All permit use with a project under a permissive or a copyleft licence. Statically linked programs contain the C++ runtime, which the GCC exception allows, and glibc, which is LGPL-2.1-or-later.
**Distributing static binaries would bring LGPL duties**, so binaries are not in this repository.

## Algorithms reimplemented from public descriptions

| Item | Origin | Status |
|---|---|---|
| SHA-256 | FIPS 180-4 | public standard |
| xoshiro256** and SplitMix64 | Blackman and Vigna | reference code is public domain (CC0) |
| FNV-1a hash | Fowler, Noll, Vo | public domain |
| Microsoft FreeCell deal numbering, extended to two decks as plspider does | widely published | used to regenerate deals for comparison |

## Other solvers consulted

| Project | Licence | What was used |
|---|---|---|
| KPatience `spidersolver2.cpp` | GPL-2.0-or-later | read in part to compare rules; no code copied |
| PySolFC | GPL-3.0 | rules read; no code copied |
| Solvitaire | see its repository | paper read; no code used |
| plspider | freeware, no source | its published solutions were replayed locally. **They are not redistributed**: no licence for them was found |

The statement that no code was copied comes from the development record. No automated similarity scan was run.

## Other distributions

The [separate laptop enumerator](https://github.com/MJ26gaming/spider-solving/tree/laptop-enumerator/laptop-enumerator) also links to [zlib](https://zlib.net/zlib_license.html) and [Zstandard](https://github.com/facebook/zstd/blob/dev/LICENSE). Its optional Python index check invokes the zstd executable. Neither library is vendored here. Check the licence notices and versions supplied with each dependency before distributing a binary or a bundled installation.
