#pragma once
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "spider/capacity.hpp"
#include "spider/card.hpp"
#include "spider/deal.hpp"
#include "spider/weights.hpp"
namespace spider {
enum class Status { SOLVED, PROVEN_UNSOLVABLE, UNKNOWN, ERROR, INTERRUPTED };
const char* statusName(Status);

struct Limits {
    double seconds = 10;               // wall clock
    std::uint64_t nodes = ~0ull;       // expanded states
    std::size_t memory = 1ull << 30;   // bytes of search structures
    const std::atomic<bool>* stop = nullptr;
};
struct Stats {
    std::uint64_t expanded = 0, generated = 0, duplicates = 0;
    std::uint64_t ttLookups = 0, ttSize = 0;
    std::size_t peakMemory = 0;
    int width = 0, attempts = 0, bestDone = 0, deepestStage = 0, maxEmpty = 0, leastHidden = 44;
    std::vector<Move> emptyLine, runLine;  // moves from the starting position to the first position that set maxEmpty and bestDone (beam search only)
    double seconds = 0;
};
struct Result {
    Status status = Status::UNKNOWN;
    std::vector<Move> solution;
    Stats stats;
    std::string method, note;
};
struct BeamConfig {
    int width = 256;
    int depth = 90;          // move cap per stock stage
    int patience = 8;        // levels without improvement of the deal pool before moving on
    int endDepth = 260, endPatience = 45;
    int noise = 0;           // amplitude of deterministic per-state score noise
    std::uint64_t seed = 0;
};
struct SolverConfig {
    std::string algorithm = "portfolio";  // portfolio beam greedy multistart dfs bestfirst exact structural
    Weights weights = defaultWeights();
    BeamConfig beam;
    int slack = 150;               // dfs/greedy: tolerated score drop below the stage's best
    int dealBonus = 400;           // bestfirst: value of each stock deal made
    int firstWidth = 32, growth = 4, maxWidth = 1 << 18;  // portfolio schedule
    std::size_t ttEntries = 1u << 22;
    std::size_t capacityStates = 2000;  // proof: abstraction size limit per position (0 = off)
    bool canonical = true;         // exact: merge column permutations after the last deal
};
Result solve(const Position&, const SolverConfig&, const Limits&);

// Proof that no column can ever be emptied and no sequence completed. See docs/proofs.md.
struct StructuralProof { bool unwinnable = false; std::vector<int> movable; /* card ids 0..103 */ };
StructuralProof proveStructurally(const Deck&);
// Stronger and slower: exhausts an abstraction that also counts landing places. states is the size of the closed set.
CapacityProof proveByCapacity(const Deck&, std::size_t maxStates);
}  // namespace spider
