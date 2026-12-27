# Rules, generator and text formats

## Ruleset `spider4-strict-v1`

1. Two 52-card decks. Deck position `i` for `i` in 0..53 is dealt to column `i % 10`, bottom card first.
   Columns 0-3 get six cards, 4-9 get five. Cards 44..53 are face up, the rest face down.
2. Stock deal `k` (0..4) puts deck position `54 + 10k + c` on column `c`, face up.
   It is legal only if all ten columns are non-empty. With fewer than ten cards left it is therefore impossible.
3. A move takes `n >= 1` face-up cards forming a same-suit descending run from the end of a column and puts them
   on a card one rank higher of any suit, or into an empty column. Kings go only to empty columns. Aces do not wrap.
4. After each move or deal: a K..A same-suit run at the end of a column is removed immediately and mandatorily, then a
   newly exposed face-down card is turned up. After a deal all ten cards are placed first, then columns are checked.
5. A deal is won when eight runs have been removed.
6. The solver knows every card. Face-down cards still cannot be moved or used as destinations.

## Generator `sha256ctr-fy-v1`

Byte stream: SHA-256 of the ASCII string `spider-research/sha256ctr-fy-v1/<dataset>/<index>/<block>` for block = 0, 1, 2...
Each digest gives four big-endian 64-bit words. Start from the ordered deck
(`card i` = rank `i % 13 + 1`, suit `CDHS[(i / 13) % 4]`), then for `i = 103..1`: with `n = i + 1`, draw words until
`x < 2^64 - (2^64 mod n)`, and swap positions `i` and `x mod n`. The rejection step removes modulo bias.
There is no short seed: the seed is the pair (dataset, index), so datasets are disjoint streams by construction.
Implemented twice (`core/src/deal.cpp`, `python/spiderlab/verify.py`) and compared in tests.
Duplicates are not removed; with 104!/2^52 distinct decks a collision is not a practical concern, and the
database would show one.

## Text formats

- Card: rank `A23456789TJQK` then suit `CDHS`. Deck: 208 characters in deck order.
- Move: `D` for a stock deal, or `<from><to><count>` with columns 0-9 and count in hexadecimal (1-d). Space separated.
- Position: `hidden|faceup/hidden|faceup/... <stock or -> <suits of removed runs or ->`, bottom card first.
