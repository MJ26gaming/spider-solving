# Laptop engine: interface for the desktop project

Status 2026-12-27: the run on deal 5740341719 is **in progress**; nothing here is a completed result for that deal.
The nine questions of `docs/laptop_questions.md` are answered in `docs/answers_to_desktop.md`.

Companion files: `src/INDEXING.md` (index, proofs of injectivity and completeness), `analysis/scc/COMPONENTS.md`
(classes and strongly connected components), `src/FEASIBILITY.md` (limits). Source: `src/spiderbm.cpp`,
`src/codec.h`, `src/classdef.h`, rules and record format in `src/enum.cpp`.

## Rules implemented

Same as `spider4-strict-v1` as I read `docs/rules_and_format.md`: deck position i<54 to column i%10, rows from position
54+10k; a move takes a suited descending face-up run onto a card one rank higher or an empty column; a deal needs all ten
columns non-empty; a suited K..A at a column end leaves at once, then a face-down card turns up; all ten cards of a row are
placed before columns are checked. Deck strings are read with ranks `A23456789TJQK`, suits `CDHS`.

One difference in bookkeeping: after the last row, columns without face-down cards are interchangeable and positions are
stored with them sorted, so **counts of positions are counts up to that symmetry**.

## Class definition

- break: face-up card u lying on face-up card l with rank(l) != rank(u)+1
- frozen part of a column: face-up cards up to and including u of its topmost break; without a break, the lowest face-up card
  if the column has face-down cards, else empty
- class = (stage, face-down counts, removed runs per suit, frozen part per column; stage 5: the frozen parts of
  face-down-free columns as a multiset)
- layer rank = 200*stage + face-down cards turned + runs removed; rank = 128*(layer rank) + (127 - number of breaks).
  Every move either stays in its class (and is reversible) or goes to a strictly higher rank.

## Index

`index = layout number * suit orders + suit order number`, as in `INDEXING.md`. One bit per configuration is an exact set.

## Formats (little-endian)

**Card:** 1..52 = 1 + suit*13 + rank, suit order C D H S, rank 0 = ace. 0 = end of column.

**Layer key (6 bytes):** bits, high to low: stage, ten 3-bit face-down counts (column 0 first), four 2-bit removed counts.

**Position record:** layer key, then for each column its face-up cards, bottom first, as 6-bit codes followed by 0, packed
low bits first. Face-down cards are not stored: they are the first d cards dealt to that column.

**Class key:** layer key, then the frozen part of each column (one byte per card) followed by a 0 byte; at stage 5 the
face-down-free non-empty frozen parts come last, sorted.

**Segment file `s_<rank>_<batch>`:** `SPBM1`, u32 rank, u32 classes; per class: u32 record length, record of one member,
u64 configurations, u64 positions, u64 pages; per page: u64 page number, u32 length, zstd frame of 4096 bytes
(32768 bits; bit o of page p is index p*32768+o, 64-bit words, bit 0 first). File ends with CRC32 of all before it.
A segment holds *arrivals*; the same class may appear in several segments and their pages must be OR-ed.

**Ledger** (text, one record per line, each followed by a space and the CRC32 of the line):

| Line | Meaning |
|---|---|
| `B states moves deals wins empty` | totals carried over from the earlier record-based runs |
| `P name rank classes positions crc` | a segment to be processed |
| `N rank classkey` | a class named in that segment (for the coverage audit) |
| `K rank classkey space seeds states moves deals empty wins` | a class closed |
| `X name` | segment consumed |
| `C batch` | commit; everything after the last `C` is discarded on restart |
| `D` | nothing left |

The run is complete and its totals valid only if `src/audit_bm.py <dir>` exits 0 (1 = failed, 3 = incomplete).

## What can be exchanged

- A **position** to test: send its record or the text format of `rules_and_format.md`; class key and index follow from it.
- The engine **discards reached sets** once a class is closed. Membership or exit listings for a particular class must be
  asked for before or computed afresh from entry positions.
- Do not treat a class as a component: a class holds many components (`COMPONENTS.md`, section 1).
