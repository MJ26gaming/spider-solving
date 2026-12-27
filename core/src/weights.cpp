#include "spider/weights.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
namespace spider {
const char* const kFeatureNames[NF] = {
    "seq", "seqlen", "off", "brk", "brkidx", "offidx", "brkup", "onhidden", "kingbottom", "bottomrank",
    "hid1", "hid2", "hid3", "hid4", "hid5", "empty1", "empty2", "empty3", "empty4", "done",
    "mobsame", "moboff", "distinct", "kingburied"};
const Weights& defaultWeights() {
    static const Weights w = {{
#include "default_weights.inc"
    }};
    return w;
}
Weights loadWeights(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("cannot open weights " + path);
    Weights w{};
    int n = 0;
    for (std::string line; std::getline(f, line);) {
        std::istringstream s(line.substr(0, line.find('#')));
        for (int v; s >> v; ++n) {
            if (n >= 3 * NF) throw std::runtime_error("too many weights");
            w[n / NF][n % NF] = v;
        }
    }
    if (n != 3 * NF) throw std::runtime_error("expected " + std::to_string(3 * NF) + " weights, got " + std::to_string(n));
    return w;
}
EvalTables expandWeights(const Weights& w) {
    EvalTables out{};
    for (int s = 0; s < 6; ++s) {
        int x[NF];
        for (int f = 0; f < NF; ++f)
            x[f] = s == 5 ? w[2][f] : int(std::lround(w[0][f] + (w[1][f] - w[0][f]) * (s / 4.0)));
        StageTable& t = out[s];
        for (int i = 0; i < 14; ++i) {
            t.same[i] = x[F_SEQ] + x[F_SEQLEN] * i;
            t.bottom[i] = x[F_BOTTOMRANK] * i + (i == 13 ? x[F_KINGBOTTOM] : 0);
            t.onHidden[i] = x[F_ONHIDDEN] * i;
            for (int r = 0; r < 14; ++r)
                t.brk[i][r] = x[F_BRK] + x[F_BRKUP] * std::max(0, r - i) + (r == 13 ? x[F_KINGBURIED] : 0);
        }
        t.off = x[F_OFF]; t.offK = x[F_OFFIDX]; t.brkK = x[F_BRKIDX];
        t.hidden[0] = 0;
        for (int i = 1; i < 6; ++i) t.hidden[i] = x[F_HID1 + i - 1];
        t.empty[0] = 0;
        for (int i = 1; i < 11; ++i) t.empty[i] = x[F_EMPTY1 + std::min(i, 4) - 1];
        t.done = x[F_DONE]; t.mobSame = x[F_MOBSAME]; t.mobOff = x[F_MOBOFF]; t.distinct = x[F_DISTINCT];
    }
    return out;
}
}  // namespace spider
