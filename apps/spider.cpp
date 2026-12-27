// Command-line front end. Orchestration (queue, database, statistics) lives in python/spiderlab.
#include <algorithm>
#include <ctime>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>
#include "spider/reference.hpp"
#include "spider/search.hpp"
#include "spider/verifier.hpp"
using namespace spider;
static std::atomic<bool> gStop{false};

struct Args {
    std::vector<std::string> pos;
    std::map<std::string, std::string> opt;
    Args(int c, char** v) {
        for (int i = 2; i < c; ++i) {
            std::string a = v[i];
            if (a.rfind("--", 0) == 0) {
                auto e = a.find('=');
                if (e != a.npos) opt[a.substr(2, e - 2)] = a.substr(e + 1);
                else if (i + 1 < c) opt[a.substr(2)] = v[++i];
                else throw std::invalid_argument(a + " needs a value");
            } else pos.push_back(a);
        }
    }
    std::string s(const std::string& k, const std::string& d) const { auto i = opt.find(k); return i == opt.end() ? d : i->second; }
    double f(const std::string& k, double d) const { auto i = opt.find(k); return i == opt.end() ? d : std::stod(i->second); }
    long long n(const std::string& k, long long d) const { auto i = opt.find(k); return i == opt.end() ? d : std::stoll(i->second); }
};
static Deck deckOf(const Args& a) {
    if (a.opt.contains("deck")) return parseDeck(a.s("deck", ""));
    if (a.opt.contains("plspider")) return plspiderDeck(std::uint32_t(a.n("plspider", 1)));
    return generateDeck(a.s("dataset", "dev"), std::uint64_t(a.n("index", 0)));
}
static SolverConfig configOf(const Args& a) {
    SolverConfig c;
    c.algorithm = a.s("algo", "portfolio");
    if (a.opt.contains("weights")) c.weights = loadWeights(a.s("weights", ""));
    c.beam.width = int(a.n("width", c.beam.width));
    c.beam.depth = int(a.n("depth", c.beam.depth));
    c.beam.patience = int(a.n("patience", c.beam.patience));
    c.beam.endPatience = int(a.n("end-patience", c.beam.endPatience));
    c.beam.noise = int(a.n("noise", c.beam.noise));
    c.beam.seed = std::uint64_t(a.n("seed", 0));
    c.slack = int(a.n("slack", c.slack));
    c.dealBonus = int(a.n("deal-bonus", c.dealBonus));
    c.firstWidth = int(a.n("first-width", c.firstWidth));
    c.growth = std::max(2, int(a.n("growth", c.growth)));
    c.maxWidth = int(a.n("max-width", c.maxWidth));
    c.capacityStates = std::size_t(a.n("capacity-states", (long long)c.capacityStates));
    c.ttEntries = std::size_t(a.n("tt", (long long)c.ttEntries));
    return c;
}
static Limits limitsOf(const Args& a) {
    Limits l;
    l.seconds = a.f("seconds", l.seconds);
    if (a.opt.contains("nodes")) l.nodes = std::uint64_t(a.n("nodes", 0));
    l.memory = std::size_t(a.f("memory-mb", 1024) * 1048576);
    l.stop = &gStop;
    return l;
}
struct Job { Result r; bool verified = false; double cpu = 0; };
static double threadCpu() {
    timespec t;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return double(t.tv_sec) + 1e-9 * double(t.tv_nsec);
}
static Job runJob(const Deck& d, const SolverConfig& cfg, const Limits& lim) {
    Job j;
    const double c0 = threadCpu();
    try {
        const auto t0 = std::chrono::steady_clock::now();
        auto proof = proveStructurally(d);
        if (proof.unwinnable) {
            j.r.status = Status::PROVEN_UNSOLVABLE;
            j.r.method = "structural";
            j.r.stats.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            for (int i : proof.movable) j.r.note += (j.r.note.empty() ? "" : ",") + std::to_string(i);
        } else if (cfg.algorithm == "structural") j.r.method = "structural";
        else j.r = solve(initialPosition(d), cfg, lim);
        if (j.r.status == Status::SOLVED) {
            auto v = verifySolution(deckText(d), movesText(j.r.solution));
            j.verified = v.ok;
            if (!v.ok) { j.r.status = Status::ERROR; j.r.note = "verifier rejected: " + v.error; }
        }
    } catch (const std::bad_alloc&) {
        j.r.status = Status::UNKNOWN; j.r.note = "out of memory";
    } catch (const std::exception& e) {
        j.r.status = Status::ERROR; j.r.note = e.what();
    }
    j.cpu = threadCpu() - c0;
    return j;
}
static std::string json(const std::string& id, const Job& j) {
    const auto& s = j.r.stats;
    std::ostringstream o;
    std::string note;
    for (char c : j.r.note) if (c != '"' && c != '\\' && c >= ' ') note += c;
    o << "{\"id\":\"" << id << "\",\"status\":\"" << statusName(j.r.status) << "\",\"verified\":" << (j.verified ? "true" : "false") << ",\"method\":\"" << j.r.method
      << "\",\"moves\":" << j.r.solution.size() << ",\"expanded\":" << s.expanded << ",\"generated\":" << s.generated << ",\"duplicates\":" << s.duplicates
      << ",\"tt_size\":" << s.ttSize << ",\"peak_memory\":" << s.peakMemory << ",\"width\":" << s.width << ",\"attempts\":" << s.attempts << ",\"best_done\":" << s.bestDone
      << ",\"stage\":" << s.deepestStage << ",\"max_empty\":" << s.maxEmpty << ",\"least_hidden\":" << s.leastHidden << ",\"wall\":" << s.seconds << ",\"cpu\":" << j.cpu << ",\"note\":\"" << note << "\",\"solution\":\"" << movesText(j.r.solution) << "\"}";
    return o.str();
}

static int cmdBench(const Args& a) {
    const auto cfg = configOf(a);
    const auto lim = limitsOf(a);
    const auto ds = a.s("dataset", "dev");
    const long long start = a.n("start", 0), count = a.n("count", 100);
    std::vector<Deck> file;
    if (a.opt.contains("file")) {  // lines whose last field is a deck
        std::ifstream f(a.s("file", ""));
        for (std::string l; std::getline(f, l);) if (l.size() >= 208) file.push_back(parseDeck(l.substr(l.size() - 208)));
    }
    const long long total = file.empty() ? count : (long long)file.size();
    std::vector<Job> jobs(static_cast<std::size_t>(total));
    std::atomic<long long> next{0};
    const auto t0 = std::chrono::steady_clock::now();
    std::vector<std::jthread> pool;
    for (int t = 0; t < a.n("threads", 8); ++t) pool.emplace_back([&] {
        for (long long i; !gStop && (i = next++) < total;) {
            const Deck d = !file.empty() ? file[std::size_t(i)] : ds == "plspider" ? plspiderDeck(std::uint32_t(start + i)) : generateDeck(ds, std::uint64_t(start + i));
            jobs[std::size_t(i)] = runJob(d, cfg, lim);
        }
    });
    pool.clear();
    const double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::map<std::string, int> tally;
    std::vector<double> times, len;
    double cpu = 0, exp = 0, gen = 0;
    for (long long i = 0; i < total; ++i) {
        auto& j = jobs[std::size_t(i)];
        ++tally[statusName(j.r.status)];
        cpu += j.cpu; exp += double(j.r.stats.expanded); gen += double(j.r.stats.generated);
        if (j.r.status == Status::SOLVED) { times.push_back(j.r.stats.seconds); len.push_back(double(j.r.solution.size())); }
        else if (a.n("list", 0)) std::printf("%lld %s stage=%d done=%d %s\n", start + i, statusName(j.r.status), j.r.stats.deepestStage, j.r.stats.bestDone, j.r.stats.expanded ? j.r.note.c_str() : "structural");
        if (a.n("json", 0)) std::puts(json(std::to_string(start + i), j).c_str());
    }
    std::ranges::sort(times); std::ranges::sort(len);
    auto q = [](auto& v, double p) { return v.empty() ? 0.0 : v[std::min(v.size() - 1, std::size_t(p * double(v.size())))]; };
    std::printf("n=%lld", total);
    for (auto& [k, v] : tally) std::printf(" %s=%d", k.c_str(), v);
    std::printf(" rate=%.4f wall=%.2fs cpu=%.2fs p50=%.4f p90=%.4f p99=%.4f p999=%.4f len50=%.0f nodes/s=%.3g gen/s=%.3g gen/deal=%.3g\n", double(tally["SOLVED"]) / double(total), wall, cpu,
                q(times, .5), q(times, .9), q(times, .99), q(times, .999), q(len, .5), exp / cpu, gen / cpu, gen / double(total));
    return tally["ERROR"] ? 1 : 0;
}

static int cmdWorker(const Args& a) {  // "<id> <deck> <seconds>" per input line, one JSON object per output line
    const auto cfg = configOf(a);
    std::string line;
    while (!gStop && std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string id, deck;
        double sec = 0;
        if (!(in >> id >> deck >> sec)) { std::cerr << "bad job line\n"; return 2; }
        auto lim = limitsOf(a);
        lim.seconds = sec;
        std::puts(json(id, runJob(parseDeck(deck), cfg, lim)).c_str());
        std::fflush(stdout);
    }
    return 0;
}

static int cmdScan(const Args& a) {  // structural proofs over a range of generated deals
    const auto ds = a.s("dataset", "explore");
    const long long start = a.n("start", 0), count = a.n("count", 1000000);
    const auto cap = std::size_t(a.n("capacity", 0));  // use the capacity proof with this many states
    std::atomic<long long> next{0}, found{0}, done{0};
    std::mutex mu;
    std::vector<std::jthread> pool;
    for (int t = 0; t < a.n("threads", 8); ++t) pool.emplace_back([&] {
        for (long long i; !gStop && (i = next.fetch_add(1024)) < count;) {
            const long long end = std::min(i + 1024, count);
            for (long long k = i; k < end; ++k) {
                const Deck d = ds == "plspider" ? plspiderDeck(std::uint32_t(start + k)) : generateDeck(ds, std::uint64_t(start + k));
                if (cap ? proveByCapacity(d, cap).unwinnable : proveStructurally(d).unwinnable) {
                    ++found;
                    std::lock_guard g(mu);
                    std::printf("%lld %s\n", start + k, deckText(d).c_str());
                }
            }
            done += end - i;
        }
    });
    pool.clear();
    std::fprintf(stderr, "scanned=%lld proven_unwinnable=%lld\n", done.load(), found.load());
    return 0;
}

static int cmdImport(const Args& a) {  // replay plspider's published wins through reference engine and verifier
    std::ifstream f(a.pos.at(0));
    long long lines = 0, wins = 0, ok = 0, other = 0;
    std::map<int, bool> games;
    for (std::string l; std::getline(f, l);) {
        ++lines;
        if (l.rfind("Won", 0) != 0) continue;
        ++wins;
        std::istringstream in(l);
        std::string tok, w;
        int game = 0;
        in >> w >> game;
        auto cut = l.find("GMT");
        if (cut == l.npos) { ++other; continue; }
        std::istringstream mv(l.substr(cut + 3));
        static constexpr int colMap[10] = {0, 4, 5, 1, 6, 7, 2, 8, 9, 3};
        const Deck d = plspiderDeck(std::uint32_t(game));
        ReferenceGame g(initialPosition(d));
        std::vector<Move> line;
        std::string err;
        while (err.empty() && mv >> tok) {
            try {
                if (tok == "D") { g.apply(Move::deal()); line.push_back(Move::deal()); continue; }
                if (tok.back() == 'C') continue;  // explicit removal; automatic here
                int from, idx, to; char sep;
                if (std::sscanf(tok.c_str(), "%d%c%d>%d", &from, &sep, &idx, &to) != 4) { err = "parse " + tok; break; }
                from = colMap[from - 1]; to = colMap[to - 1];
                const int size = int(g.position().columns[std::size_t(from)].size());
                const int n = sep == '#' ? idx : size - idx + 1;
                Move m{std::uint8_t(from), std::uint8_t(to), std::uint8_t(n)};
                g.apply(m);
                line.push_back(m);
            } catch (const std::exception& e) { err = tok + ": " + e.what(); }
        }
        g.checkConservation();
        if (err.empty() && g.won() && verifySolution(deckText(d), movesText(line)).ok) { ++ok; games[game] = true; }
        else if (other++ < a.n("show", 5)) std::cout << "game " << game << " after " << line.size() << " moves: " << (err.empty() ? "not won" : err) << '\n' << (a.n("dump", 0) ? g.position().dump() : "");
    }
    std::cout << "lines=" << lines << " wins=" << wins << " replayed_ok=" << ok << " distinct_games=" << games.size() << " rejected=" << other << '\n';
    return 0;
}

int main(int argc, char** argv) try {
    std::signal(SIGTERM, [](int) { gStop = true; });
    std::signal(SIGINT, [](int) { gStop = true; });
    const std::string cmd = argc > 1 ? argv[1] : "";
    const Args a(argc, argv);
    if (cmd == "info") {
        std::cout << "{\"build\":\"" SPIDER_BUILD "\",\"configured_rev\":\"" SPIDER_CONFIGURED_REV "\",\"generator\":\"" << kGeneratorVersion << "\",\"ruleset\":\"" << kRulesetVersion << "\"}\n";
    } else if (cmd == "generate") {
        const auto s = a.n("start", 0), n = a.n("count", 1);
        for (long long i = s; i < s + n; ++i) std::cout << i << ' ' << deckText(a.s("dataset", "dev") == "plspider" ? plspiderDeck(std::uint32_t(i)) : generateDeck(a.s("dataset", "dev"), std::uint64_t(i))) << '\n';
    } else if (cmd == "solve") {
        auto j = runJob(deckOf(a), configOf(a), limitsOf(a));
        std::cout << json(a.s("index", "deal"), j) << '\n';
    } else if (cmd == "worker") return cmdWorker(a);
    else if (cmd == "bench") return cmdBench(a);
    else if (cmd == "scan") return cmdScan(a);
    else if (cmd == "import-plspider") return cmdImport(a);
    else if (cmd == "show") {
        std::cout << initialPosition(deckOf(a)).dump() << "deck " << deckText(deckOf(a)) << '\n';
    } else if (cmd == "replay") {  // --solution "..." [--every 1]
        ReferenceGame g(initialPosition(deckOf(a)));
        int i = 0;
        for (Move m : parseMoves(a.s("solution", ""))) { g.apply(m); g.checkConservation(); std::cout << "move " << ++i << ": " << moveText(m) << '\n' << g.position().dump() << '\n'; }
        std::cout << (g.won() ? "WON\n" : "not won\n");
    } else if (cmd == "verify") {
        auto v = verifySolution(deckText(deckOf(a)), a.s("solution", ""));
        std::cout << (v.ok ? "VALID" : "INVALID " + v.error) << " moves=" << v.moves << '\n';
        return v.ok ? 0 : 1;
    } else if (cmd == "capacity") {
        auto e = proveByCapacity(deckOf(a), std::size_t(a.n("max-states", 50000000)));
        std::cout << (e.unwinnable ? "PROVEN_UNSOLVABLE" : "no proof") << " states=" << e.states << '\n';
    } else if (cmd == "exhaust") {  // re-enumerate with the reference engine; independent of the exact solver
        auto e = enumerateReachable(initialPosition(deckOf(a)), {}, std::size_t(a.n("max-states", 1000000)));
        std::cout << "states=" << e.states << " complete=" << e.complete << " winnable=" << e.winnable << '\n';
    } else {
        std::cerr << "usage: spider {info|generate|solve|worker|bench|scan|show|replay|verify|capacity|exhaust|import-plspider} [--key value ...]\n"
                     "deal selection: --dataset D --index I | --deck <208 chars> | --plspider N\n"
                     "solving: --algo portfolio|beam|greedy|multistart|dfs|bestfirst|exact|structural --seconds S --nodes N --memory-mb M --width W --weights FILE ...\n";
        return 2;
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << '\n';
    return 2;
}
