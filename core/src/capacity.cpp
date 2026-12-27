#include "spider/capacity.hpp"
#include "spider/search.hpp"
namespace spider {
CapacityProof proveByCapacity(const Deck& d, std::size_t maxStates) {
    const Position p = initialPosition(d);
    const Card* col[10];
    int n[10];
    for (int c = 0; c < 10; ++c) { col[c] = p.columns[c].data(); n[c] = int(p.columns[c].size()); }
    return capacityProof<10, 13>(col, n, p.stock.data(), 5, maxStates);
}
}  // namespace spider
