// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  tests/test_main.cpp  -  unit tests (no external framework needed)
//  Build & run:  make test
// ============================================================================
#include <functional>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "MMU.hpp"
#include "PageReplacer.hpp"
#include "RefGen.hpp"
#include "Simulator.hpp"

using namespace vmsim;

static int g_pass = 0, g_fail = 0;

#define CHECK(cond)                                                            \
    do {                                                                       \
        if (cond) ++g_pass;                                                    \
        else { ++g_fail; std::cout << "    FAILED: " #cond "  (line "          \
                                   << __LINE__ << ")\n"; }                     \
    } while (0)

#define CHECK_EQ(a, b)                                                         \
    do {                                                                       \
        auto _a = (a); auto _b = (b);                                          \
        if (_a == _b) ++g_pass;                                                \
        else { ++g_fail; std::cout << "    FAILED: " #a " == " #b "  (got "    \
                                   << _a << ", expected " << _b << ", line "   \
                                   << __LINE__ << ")\n"; }                     \
    } while (0)

static void test(const std::string& name, const std::function<void()>& fn)
{
    int before = g_fail;
    fn();
    std::cout << (g_fail == before ? "  [PASS] " : "  [FAIL] ") << name << "\n";
}

static int faults(Algorithm a, const std::vector<int>& r, int f)
{
    return simulate(a, r, f).faults;
}

static const std::vector<int> TEXTBOOK =
    { 7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1 };
static const std::vector<int> BELADY = { 1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5 };

int main()
{
    std::cout << "\n  Running unit tests...\n\n";

    // ---- Known answers from Silberschatz, "Operating System Concepts" ----
    test("Textbook string, 3 frames: FIFO=15, LRU=12, OPT=9", [] {
        CHECK_EQ(faults(Algorithm::FIFO, TEXTBOOK, 3), 15);
        CHECK_EQ(faults(Algorithm::LRU,  TEXTBOOK, 3), 12);
        CHECK_EQ(faults(Algorithm::OPT,  TEXTBOOK, 3), 9);
    });

    test("Belady string: FIFO 3 frames=9, 4 frames=10 (anomaly)", [] {
        CHECK_EQ(faults(Algorithm::FIFO, BELADY, 3), 9);
        CHECK_EQ(faults(Algorithm::FIFO, BELADY, 4), 10);
    });

    test("Belady string: LRU 3->10, 4->8 ; OPT 3->7, 4->6", [] {
        CHECK_EQ(faults(Algorithm::LRU, BELADY, 3), 10);
        CHECK_EQ(faults(Algorithm::LRU, BELADY, 4), 8);
        CHECK_EQ(faults(Algorithm::OPT, BELADY, 3), 7);
        CHECK_EQ(faults(Algorithm::OPT, BELADY, 4), 6);
    });

    // ---- Hand-traced answers (see report, section 6) ----
    test("Belady string, 3 frames: CLOCK=9, LFU=10 (hand traced)", [] {
        CHECK_EQ(faults(Algorithm::CLOCK, BELADY, 3), 9);
        CHECK_EQ(faults(Algorithm::LFU,   BELADY, 3), 10);
    });

    test("CLOCK gives a second chance to a referenced page", [] {
        // frames {1,2,3}, all reference bits = 1. When 4 arrives the hand
        // clears every bit and comes back to frame 0 -> page 1 evicted.
        // When 5 arrives frame 1 (page 2) now has bit 0 -> page 2 evicted.
        ClockReplacer c(3);
        std::vector<int> r = { 1, 2, 3, 1, 4, 5 };
        for (std::size_t i = 0; i < r.size(); ++i) c.access(r[i], r, i);
        CHECK_EQ(c.frames()[0], 4);
        CHECK_EQ(c.frames()[1], 5);
        CHECK_EQ(c.frames()[2], 3);
    });

    test("LRU evicts least recently used page", [] {
        LruReplacer l(3);
        std::vector<int> r = { 1, 2, 3, 1, 4 };    // 2 is LRU when 4 arrives
        AccessResult last;
        for (std::size_t i = 0; i < r.size(); ++i) last = l.access(r[i], r, i);
        CHECK_EQ(last.victim, 2);
    });

    test("OPT evicts the page used farthest in the future", [] {
        OptimalReplacer o(3);
        std::vector<int> r = { 1, 2, 3, 4, 1, 2 };  // 3 never used again
        AccessResult a;
        for (std::size_t i = 0; i < 4; ++i) a = o.access(r[i], r, i);
        CHECK_EQ(a.victim, 3);
    });

    test("LFU evicts least frequently used page", [] {
        LfuReplacer l(2);
        std::vector<int> r = { 1, 1, 2, 3 };        // 1 used twice, 2 once
        AccessResult a;
        for (std::size_t i = 0; i < r.size(); ++i) a = l.access(r[i], r, i);
        CHECK_EQ(a.victim, 2);
    });

    // ---- Properties that must hold for ANY reference string ----
    test("Properties on 300 random strings (all algorithms)", [] {
        for (unsigned seed = 1; seed <= 300; ++seed) {
            Pattern p = seed % 3 == 0 ? Pattern::Uniform
                       : seed % 3 == 1 ? Pattern::Locality : Pattern::Loop;
            auto r = generateRefs(p, 60, 2 + seed % 12, seed);
            int distinct = static_cast<int>(std::set<int>(r.begin(), r.end()).size());
            for (int f = 1; f <= 8; ++f) {
                int opt = faults(Algorithm::OPT, r, f);
                for (Algorithm a : allAlgorithms()) {
                    SimResult s = simulate(a, r, f);
                    CHECK(s.faults + s.hits == static_cast<int>(r.size()));
                    CHECK(s.faults >= distinct);        // compulsory misses
                    CHECK(s.faults >= opt);             // OPT is optimal
                    CHECK(s.replacements == std::max(0, s.faults - f) ||
                          s.faults <= f);
                    if (f >= distinct) CHECK_EQ(s.faults, distinct);
                    if (f == 1) {                       // 1 frame: every change faults
                        int expect = 1;
                        for (std::size_t i = 1; i < r.size(); ++i) expect += r[i] != r[i - 1];
                        CHECK_EQ(s.faults, expect);
                    }
                }
            }
        }
    });

    test("Stack algorithms (LRU, OPT) never show Belady's anomaly", [] {
        for (unsigned seed = 1; seed <= 300; ++seed) {
            auto r = generateRefs(Pattern::Uniform, 40, 7, seed);
            for (Algorithm a : { Algorithm::LRU, Algorithm::OPT })
                for (int f = 1; f < 8; ++f)
                    CHECK(faults(a, r, f + 1) <= faults(a, r, f));
        }
    });

    // ---- Input parsing ----
    test("Reference string parser", [] {
        auto r = parseRefString("7 0,1  2\n# comment\n3 # tail");
        CHECK_EQ(r.size(), std::size_t(5));
        CHECK_EQ(r[4], 3);
        bool threw = false;
        try { parseRefString("1 2 x"); } catch (const std::exception&) { threw = true; }
        CHECK(threw);
        threw = false;
        try { parseRefString("1 -2"); } catch (const std::exception&) { threw = true; }
        CHECK(threw);
    });

    test("Generators are reproducible and in range", [] {
        auto a = generateRefs(Pattern::Locality, 500, 16, 7);
        auto b = generateRefs(Pattern::Locality, 500, 16, 7);
        CHECK(a == b);
        for (int p : a) CHECK(p >= 0 && p < 16);
    });

    test("Algorithm names parse", [] {
        Algorithm a;
        CHECK(parseAlgorithm("lru", a) && a == Algorithm::LRU);
        CHECK(parseAlgorithm("Optimal", a) && a == Algorithm::OPT);
        CHECK(!parseAlgorithm("xyz", a));
    });

    // ---- MMU / address translation ----
    test("MMU: address split, TLB hits, faults and invalid addresses", [] {
        MMUConfig c;
        c.pageSize = 256; c.numPages = 16; c.numFrames = 2; c.tlbSize = 2;
        c.alg = Algorithm::FIFO;
        std::vector<MemOp> ops = {
            { 0x000, false },   // page 0  -> fault (frame 0)
            { 0x010, false },   // page 0  -> TLB hit
            { 0x1FF, true  },   // page 1  -> fault (frame 1)
            { 0x020, false },   // page 0  -> TLB hit
            { 0x2AB, false },   // page 2  -> fault, evicts page 0 (FIFO)
            { 0x005, false },   // page 0  -> fault again, evicts page 1 (dirty)
            { 99999, false } }; // outside 16*256 = 4096 -> invalid
        MMU m(c);
        MMUStats s = m.run(ops, nullptr);
        CHECK_EQ(s.faults, 4);
        CHECK_EQ(s.tlbHits, 2);
        CHECK_EQ(s.ptHits, 0);
        CHECK_EQ(s.invalid, 1);
        CHECK_EQ(s.evictions, 2);
        CHECK_EQ(s.dirtyWritebacks, 1);
    });

    test("MMU without TLB uses page-table hits; bigger TLB never hurts (LRU)", [] {
        MMUConfig c; c.numPages = 32; c.numFrames = 8; c.alg = Algorithm::LRU;
        auto ops = generateAddresses(3000, c, 3);
        c.tlbSize = 0;
        MMUStats none = MMU(c).run(ops, nullptr);
        CHECK_EQ(none.tlbHits, 0);
        CHECK(none.ptHits > 0);
        double prev = -1;
        for (int t : { 1, 2, 4, 8 }) {
            c.tlbSize = t;
            MMUStats s = MMU(c).run(ops, nullptr);
            CHECK(s.faults == none.faults);    // TLB does not change faults
            CHECK(s.tlbHitRate() >= prev);
            prev = s.tlbHitRate();
        }
    });

    std::cout << "\n  Checks passed: " << g_pass << "   failed: " << g_fail << "\n";
    std::cout << (g_fail ? "  SOME TESTS FAILED\n" : "  ALL TESTS PASSED\n");
    return g_fail ? 1 : 0;
}
