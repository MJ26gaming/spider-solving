// Linear evaluation weights. Higher scores are better. Purely heuristic: never used for proofs.
#pragma once
#include <array>
#include <cstdint>
#include <string>
namespace spider {
enum Feature {
    F_SEQ, F_SEQLEN, F_OFF, F_BRK, F_BRKIDX, F_OFFIDX, F_BRKUP, F_ONHIDDEN, F_KINGBOTTOM, F_BOTTOMRANK,
    F_HID1, F_HID2, F_HID3, F_HID4, F_HID5, F_EMPTY1, F_EMPTY2, F_EMPTY3, F_EMPTY4, F_DONE,
    F_MOBSAME, F_MOBOFF, F_DISTINCT, F_KINGBURIED, NF
};
extern const char* const kFeatureNames[NF];
// Three anchors: opening (0 deals done), late (4 deals done), endgame (stock exhausted).
// Stages 0..4 interpolate linearly between the first two.
using Weights = std::array<std::array<int, NF>, 3>;
const Weights& defaultWeights();
Weights loadWeights(const std::string& path);  // 3*NF whitespace-separated integers, '#' comments

struct StageTable {  // weights expanded into lookup tables for one stage
    int same[14], off, offK, brk[14][14], brkK, bottom[14], onHidden[14], hidden[6], empty[11], done, mobSame, mobOff, distinct;
};
using EvalTables = std::array<StageTable, 6>;
EvalTables expandWeights(const Weights&);
}  // namespace spider
