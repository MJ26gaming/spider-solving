// firstevent THREADS BLOCK MAXBLOCK MAXNEXT < "id deck": can any column ever be emptied or run completed? Same proof as tools/enumerate, with far less memory.
// Stage by stage: the starting positions of a stage are taken in blocks of BLOCK neighbours; each block's play inside the stage is listed on its own and thrown away. Only the starting positions of the next stage are kept.
// A position is dropped only if the structural rule condemns it. All positions are compared in full. Positions shared by blocks are walked again, never missed.
// 5th argument SAMPLE: cost estimate only. Each stage continues from SAMPLE random starts, 6th argument: folder for the sampled starts (for tools/supportpos). Prints ESTIMATE, never a verdict.
// 7th argument SUPPORT: before a stage is walked, starts that the support rule (docs/exact_search.md) condemns within SUPPORT abstract states are dropped. The rule proves that the position cannot be won; only if its abstract search meets no event either does it prove that no event can follow. The two are counted apart: LOST-NO-EVENT and LOST (cannot be won, an event is not excluded). Reaching the limit drops nothing.
// 8th argument ORDER=1: both rules also use that face-down cards leave a column one at a time (docs/proofs.md, order rule).
// 9th argument THROUGH=1: play goes on after an event; only a win stops it (WIN). LOST then means: every line of play ends in positions that the rules condemn or that have no moves. The support rule is also applied inside the last stage.
// 10th argument MEMO (million entries, roughly 200 MB each; needs THROUGH and ORDER): the support rule is applied to every start of a stage when it is produced, only survivors are stored, and verdicts on abstract states are shared between positions (support_memo.hpp).
// 11th argument FROM (default 4): with MEMO, starts of earlier stages are not tested.
// 12th argument START: file written by an earlier run to FOLDER (its uncondemned starts of the last stage); only the last stage is done. The two outputs together are the proof.
// 13th argument LASTMAX (default MAXBLOCK; 12th must be given, - for none): with MEMO, the limit for the one set of positions of the last stage. MAXBLOCK then holds per block and thread in the stages before.
// 14th argument KEEP (default 4): the starts of stage KEEP + 1 are written to FOLDER as well. START may be a file of any stage; the run then begins there, and its verdict is about those starts only.
// So a long stage can be done in chunks: list to stage 3 with KEEP 3 and MAXSTAGE 3 (15th argument: stop after this stage, verdict STARTS), cut the file of stage 4 into pieces with their own headers, run each. All pieces LOST-STARTS and the first run together prove the deal lost.
// Verdicts: LOST-NO-EVENT proof that no event is possible; LOST proof that the deal cannot be won; EVENT s with the position; LIMIT s: a block exceeded MAXBLOCK positions or the next stage MAXNEXT; nothing known from there on.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <random>
#include <sstream>
#include <thread>
#include <unordered_set>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
#include "spider/support.hpp"
#include "spider/support_memo.hpp"
using namespace spider;
using B = Board<>;
// Compact lossless form: lengths and hidden counts in 10 + 10 bytes, then the cards. The stage is common to a whole set.
static std::string shrink(const Packed& p) { int n = 0; for (int c = 0; c < 10; ++c) n += p.len[c]; std::string s(std::size_t(20 + n), 0); for (int c = 0; c < 10; ++c) { s[std::size_t(c)] = char(p.len[c]); s[std::size_t(10 + c)] = char(p.hidden[c]); } std::memcpy(s.data() + 20, p.cards, std::size_t(n)); return s; }
static Packed grow(const std::string& s, int stage) { Packed p; std::memset(&p, 0, sizeof p); for (int c = 0; c < 10; ++c) { p.len[c] = decltype(p.len[c] + 0)(s[std::size_t(c)]); p.hidden[c] = decltype(p.hidden[c] + 0)(s[std::size_t(10 + c)]); } std::memcpy(p.cards, s.data() + 20, s.size() - 20); p.dealt = std::uint8_t(stage); p.done = std::uint8_t((54 + 10 * stage - int(s.size() - 20)) / 13); return p; }
struct Hash { std::size_t operator()(const std::string& s) const { return std::hash<std::string_view>{}(s); } };
int main(int argc, char** a) {
    const std::size_t sample = argc > 5 ? std::size_t(atoll(a[5])) : 0; bool sampled = false; const std::size_t support = argc > 7 ? std::size_t(atoll(a[7])) : 0;
    const bool order = argc > 8 && atoi(a[8]);
    const bool through = argc > 9 && atoi(a[9]);
    const std::size_t cacheSize = argc > 10 ? std::size_t(atoll(a[10])) << 20 : 0; const int kings[4] = {2, 2, 2, 2}; if (cacheSize && (!through || !order)) return 2;
    const int keepStage = argc > 14 ? atoi(a[14]) : 4, maxStage = argc > 15 ? atoi(a[15]) : 5; const std::size_t lastMax = std::size_t(atoll(a[argc > 13 ? 13 : 3]));
    const int from = argc > 11 ? atoi(a[11]) : 4;
    const int T = atoi(a[1]); const std::size_t block = std::size_t(atoll(a[2])), maxBlock = std::size_t(atoll(a[3])), maxNext = std::size_t(atoll(a[4])); static const EvalTables none = expandWeights(Weights{});
    std::string id, deck;
    while (std::cin >> id >> deck) {
        const auto t0 = std::chrono::steady_clock::now(); const auto p = initialPosition(parseDeck(deck)); std::string verdict; SupportMemo<10, 13> memo(std::max<std::size_t>(cacheSize, 1)); std::atomic<std::size_t> total{0}; std::size_t mayEvent = 0; std::atomic<std::size_t> tested{0}, over{0};
        std::vector<std::string> layer; { B b; b.init(p.stock, none); b.load(p); Packed s; b.saveCanonical(s); layer.push_back(shrink(s)); }
        int first = 0; if (argc > 12 && a[12][0] != '-') { layer.clear(); std::ifstream f(a[12]); std::string w, d2, l; f >> w >> d2; if (d2 != deck) return 3; std::getline(f, l); std::size_t want = 0; f >> w >> first >> want; std::getline(f, l); if (w != "stage" || first < 1 || first > 5) return 3;
            while (std::getline(f, l)) { std::string x(20, 0), cards; int c = 0; std::istringstream in(l); for (std::string col; std::getline(in, col, '/'); ++c) { const auto bar = col.find('|'); x[std::size_t(10 + c)] = char(std::stoi(col.substr(0, bar))); x[std::size_t(c)] = char((col.size() - bar - 1) / 2); for (std::size_t k = bar + 1; k + 1 < col.size(); k += 2) cards.push_back(char(parseCard(col.substr(k, 2)))); } layer.push_back(x + cards); } if (layer.size() != want) { std::cerr << "starts missing\n"; return 3; } }
        for (int stage = first; stage <= 5 && verdict.empty(); ++stage) {
            if (cacheSize && stage) {} else if (support && stage) {
                std::atomic<std::size_t> i{0}, lost{0}, limit{0}, states{0}, ev{0}; const std::size_t before = layer.size(); std::vector<char> gone(before);
                { std::vector<std::jthread> pool; for (int k = 0; k < T; ++k) pool.emplace_back([&] { for (std::size_t j; (j = i++) < before;) {
                    if (j % 1000000 == 999999) std::cerr << "  " << id << " stage " << stage << " support " << j + 1 << '/' << before << " condemned " << lost << " without excluding an event " << ev << " t=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
                    const auto p1 = grow(layer[j], stage); std::vector<Card> cards[10]; const Card* col[10]; int len[10]; std::size_t at0 = 20;
                    for (int c = 0; c < 10; ++c) { len[c] = p1.len[c]; for (int q = 0; q < len[c]; ++q) cards[c].push_back(Card(layer[j][at0++])); col[c] = cards[c].data(); }
                    const auto r = supportProof<10, 13>(col, len, p.stock.data() + stage * 10, 5 - stage, support, order ? p1.hidden : nullptr); states += r.states; if (r.lost) { gone[j] = 1; ++lost; ev += r.event; } else if (r.limit) ++limit; } }); }
                std::size_t w = 0; for (std::size_t j = 0; j < before; ++j) if (!gone[j]) { if (w != j) layer[w] = std::move(layer[j]); ++w; } layer.resize(w); layer.shrink_to_fit(); mayEvent += ev;
                std::cout << "  " << id << " stage " << stage << ": support rule condemns " << lost << " of " << before << " starts (" << ev << " of these without excluding an event), over limit " << limit << ", abstract states " << states << std::endl;
                if (layer.empty()) { verdict = sampled ? "ESTIMATE no survivors in the sample" : mayEvent || through ? "LOST" : "LOST-NO-EVENT"; break; }
            }
            if (cacheSize && stage == 5) {  // last stage: one set of positions for all threads, so that nothing is walked twice. At most MAXBLOCK positions.
                constexpr int M = 1024; std::vector<std::unordered_set<std::string, Hash>> seen(M); std::vector<std::mutex> lock(M); std::mutex mu; std::vector<const std::string*> todo; std::atomic<std::size_t> count{0}, cut{0}, over5{0}, done5{0}; std::atomic<int> stop{0}, idle{0}; std::string where;
                const auto add = [&](std::string&& x, std::vector<const std::string*>& mine) { const auto h = Hash{}(x) >> 54; std::lock_guard g(lock[h]); auto [it, f] = seen[h].insert(std::move(x)); if (f) { mine.push_back(&*it); ++count; } };
                const std::size_t starts = layer.size(); for (auto& x : layer) add(std::string(x), todo);
                { std::vector<std::jthread> pool; for (int k = 0; k < T; ++k) pool.emplace_back([&] {
                    auto b = std::make_unique<B>(); b->init(p.stock, none); Move mv[B::kMaxMoves + 1]; Undo u; std::vector<const std::string*> mine; bool resting = false;
                    while (!stop) {
                        if (mine.empty()) { std::lock_guard g(mu); if (!todo.empty()) { if (resting) { resting = false; --idle; } const std::size_t n = std::min<std::size_t>(todo.size(), 64); mine.assign(todo.end() - std::ptrdiff_t(n), todo.end()); todo.resize(todo.size() - n); } else { if (!resting) { resting = true; ++idle; } if (idle == T) return; } }
                        if (mine.empty()) { std::this_thread::sleep_for(std::chrono::microseconds(200)); continue; }
                        if (mine.size() > 4096 || (idle && mine.size() > 1)) { std::lock_guard g(mu); const auto half = mine.size() > 4096 ? std::ptrdiff_t(64) : std::ptrdiff_t(mine.size() / 2); todo.insert(todo.end(), mine.begin(), mine.end() - half); mine.erase(mine.begin(), mine.end() - half); }
                        if (const std::size_t d = ++done5; d % 100000 == 0) std::cerr << "  " + id + " stage 5 handled " + std::to_string(d) + " met " + std::to_string(count) + " condemned " + std::to_string(cut) + " over limit " + std::to_string(over5) + " memo " + std::to_string(memo.size()) + " t=" + std::to_string(std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count()) + "\n";
                        const std::string* x = mine.back(); mine.pop_back(); b->load(grow(*x, 5));
                        if (b->done == 8) { std::lock_guard g(mu); if (!stop.exchange(1)) where = "won position"; break; }
                        const Fate f = memo(*b, long(support), kings); if (f == Fate::LOST) { ++cut; continue; } over5 += f == Fate::UNKNOWN;
                        if (count > lastMax) { stop = 2; break; }
                        const int n = b->moves(mv, true); for (int m = 0; m < n; ++m) { b->make(mv[m], u); if (b->done == 8 && !stop.exchange(1)) { b->unmake(u); std::lock_guard g(mu); where = b->position().text(); break; } Packed w; b->saveCanonical(w); add(shrink(w), mine); b->unmake(u); }
                    } }); }
                total += count; std::cout << "  " << id << " stage 5: starts " << starts << " positions " << count << " condemned " << cut << " over limit " << over5 << " memo " << memo.size() << std::endl;
                verdict = stop == 1 ? "WIN 5\n" + where : stop == 2 ? "LIMIT 5" : sampled ? "ESTIMATE no survivors in the sample" : "LOST"; break;
            }
            constexpr int SH = 256; std::vector<std::unordered_set<std::string, Hash>> next(SH); std::vector<std::mutex> lock(SH); std::atomic<std::size_t> at{0}, kept{0}, walked{0}, cut{0}, condemned{0}, biggest{0}, doneBlocks{0}; std::atomic<int> stop{0}; std::string where; std::mutex mu;
            std::atomic<std::size_t> stageTests{0}, stageLost{0};
            const auto condemns = [&](const B& b) {  // b: a start of the next stage
                if (stage + 1 < from) return false;
                if (const std::size_t n = stageTests; n > 4000 && stageLost * 50 < n) return false;  // not worth it at this stage; leaving a test out is always allowed
                const Fate f = memo(b, long(support), kings); ++tested; ++stageTests; stageLost += f == Fate::LOST; over += f == Fate::UNKNOWN; return f == Fate::LOST; };
            const Card* stock = p.stock.data() + stage * 10; const std::size_t blocks = (layer.size() + block - 1) / block;
            const auto stuck = [&](const B& b, const Card* rest, int left) { const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) { col[c] = b.card[c]; len[c] = b.len[c]; } return order ? Support<10, 13>(col, len, rest, left, b.hidden).stuck() : provablyStuck<10, 13>(col, len, rest, left); };
            { std::vector<std::jthread> pool; for (int k = 0; k < T; ++k) pool.emplace_back([&] {
                auto b = std::make_unique<B>(); b->init(p.stock, none); Move mv[B::kMaxMoves + 1]; Undo u;
                for (std::size_t q; !stop && (q = at++) < blocks;) {
                    std::unordered_set<std::string, Hash> seen; std::vector<const std::string*> todo;
                    for (std::size_t i = q * block; i < std::min(layer.size(), (q + 1) * block); ++i) { auto [it, f] = seen.insert(layer[i]); if (f) todo.push_back(&*it); }
                    while (!todo.empty() && !stop) {
                        const std::string& s = *todo.back(); todo.pop_back(); b->load(grow(s, stage));
                        int e = b->done; for (int c = 0; c < 10; ++c) e += !b->len[c];
                        if (through ? b->done == 8 : e > 0) { std::lock_guard g(mu); if (!stop.exchange(1)) where = b->position().text(); break; }
                        if (stuck(*b, stock, 5 - stage)) { ++cut; continue; }
                        if (through && stage == 5 && support) { const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; } if (cacheSize ? memo(*b, long(support), kings) == Fate::LOST : supportProof<10, 13>(col, len, stock, 0, support, order ? b->hidden : nullptr).lost) { ++cut; continue; } }
                        if (seen.size() > maxBlock) { stop = 2; break; }
                        const int n = b->moves(mv, true);
                        if (stage < 5 && b->canDeal()) { b->make(Move::deal(), u); bool ev = b->done && !through; if (ev) { std::lock_guard g(mu); if (!stop.exchange(1)) where = b->position().text(); }
                            else if (stuck(*b, stock + 10, 4 - stage)) ++condemned;
                            else { Packed w; b->saveCanonical(w); auto x = shrink(w); const auto hx = Hash{}(x), h = hx >> 56; bool drop = false; if (cacheSize) { { std::lock_guard g(lock[h]); drop = next[h].contains(x); } if (!drop) { b->load(w); drop = condemns(*b); if (drop) ++condemned; b->load(grow(s, stage)); b->make(Move::deal(), u); } }
                              if (!drop) { std::lock_guard g(lock[h]); if (next[h].insert(std::move(x)).second && ++kept > maxNext) stop = 3; } }
                            b->unmake(u); }
                        for (int m = 0; m < n; ++m) { b->make(mv[m], u); Packed w; b->saveCanonical(w); if (b->done && (!through || b->done == 8)) { std::lock_guard g(mu); if (!stop.exchange(1)) where = b->position().text(); } auto [it, f] = seen.insert(shrink(w)); if (f) todo.push_back(&*it); b->unmake(u); }
                    }
                    walked += seen.size(); auto o = biggest.load(); while (o < seen.size() && !biggest.compare_exchange_weak(o, seen.size())); const auto d = ++doneBlocks;
                    if (d % std::max<std::size_t>(1, blocks / 20) == 0) { std::lock_guard g(mu); std::cerr << "  " << id << " stage " << stage << " block " << d << '/' << blocks << " walked " << walked << " biggest " << biggest << " next " << kept << " t=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl; }
                } }); }
            total += walked; std::cout << "  " << id << " stage " << stage << ": starts " << layer.size() << " walked " << walked << " cut " << cut << " condemned-after-deal " << condemned << " next " << kept << " largest-block " << biggest; if (cacheSize) std::cout << " | support tests " << tested << " over limit " << over << " memo " << memo.size(); std::cout << std::endl;
            if (stop == 1) verdict = (through ? "WIN " : "EVENT ") + std::to_string(stage) + "\n" + where; else if (stop) verdict = "LIMIT " + std::to_string(stage) + (stop == 2 ? " block" : " next"); else if (!kept) verdict = sampled ? "ESTIMATE no survivors in the sample" : mayEvent || through ? "LOST" : "LOST-NO-EVENT";
            layer.clear(); layer.reserve(kept); for (auto& s : next) { while (!s.empty()) layer.push_back(std::move(s.extract(s.begin()).value())); } std::sort(layer.begin(), layer.end());
            if (sample && layer.size() > sample) { sampled = true; std::mt19937_64 g(1); std::shuffle(layer.begin(), layer.end(), g); layer.resize(sample); std::sort(layer.begin(), layer.end()); }
            if ((sample || cacheSize) && argc > 6 && a[6][0] != '-' && (stage < 5 && (sample || stage == 4 || stage == keepStage)) && !layer.empty()) {
                std::ofstream f(std::string(a[6]) + "/" + id + "_" + std::to_string(stage + 1) + ".cert"); f << "deck " << deck << "\nstage " << stage + 1 << ' ' << layer.size() << '\n';
                for (auto& s : layer) { std::size_t k = 20; for (int c = 0; c < 10; ++c) { if (c) f << '/'; f << int(s[std::size_t(10 + c)]) << '|'; for (int j = 0; j < s[std::size_t(c)]; ++j) f << cardText(Card(s[k++])); } f << '\n'; } }
            if (verdict.empty() && stage >= maxStage && stage < 5 && !layer.empty()) verdict = "STARTS stage=" + std::to_string(stage + 1) + " n=" + std::to_string(layer.size());
        }
        if (first > 0 && verdict == "LOST") verdict = "LOST-STARTS";  // says nothing about the deal by itself
        std::cout << id << ' ' << verdict << " walked=" << total << " s=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
    }
}
