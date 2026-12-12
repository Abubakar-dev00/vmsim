// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  Experiments.cpp
// ============================================================================
#include "Experiments.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <ostream>

#include "RefGen.hpp"
#include "Simulator.hpp"

namespace vmsim {

// Create the folder that will hold `path` (e.g. results/) if missing.
static void ensureParent(const std::string& path)
{
    std::filesystem::path p(path);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());
}

void compareAlgorithms(const std::vector<int>& refs, int fmin, int fmax,
                       const std::string& csvPath, std::ostream& out)
{
    std::ofstream csv;
    if (!csvPath.empty()) {
        ensureParent(csvPath);
        csv.open(csvPath);
        if (!csv) out << "  (warning: cannot write " << csvPath << ")\n";
        else {
            csv << "frames";
            for (Algorithm a : allAlgorithms()) csv << ',' << algorithmShort(a);
            csv << '\n';
        }
    }

    const int W = 9, width = 8 + W * static_cast<int>(allAlgorithms().size());
    out << "\n  Page faults per algorithm  (reference string length = "
        << refs.size() << ")\n  " << std::string(width, '=') << "\n  "
        << std::left << std::setw(8) << "Frames" << std::right;
    for (Algorithm a : allAlgorithms()) out << std::setw(W) << algorithmShort(a);
    out << "\n  " << std::string(width, '-') << "\n";

    std::map<Algorithm, long> total;
    for (int f = fmin; f <= fmax; ++f) {
        out << "  " << std::left << std::setw(8) << f << std::right;
        if (csv) csv << f;
        for (Algorithm a : allAlgorithms()) {
            int faults = simulate(a, refs, f).faults;
            total[a] += faults;
            out << std::setw(W) << faults;
            if (csv) csv << ',' << faults;
        }
        out << "\n";
        if (csv) csv << '\n';
    }
    out << "  " << std::string(width, '-') << "\n  " << std::left << std::setw(8)
        << "Total" << std::right;
    for (Algorithm a : allAlgorithms()) out << std::setw(W) << total[a];
    out << "\n";

    long bestTotal = -1;
    for (Algorithm a : allAlgorithms())
        if (a != Algorithm::OPT && (bestTotal < 0 || total[a] < bestTotal)) bestTotal = total[a];
    std::string best;
    int ties = 0;
    for (Algorithm a : allAlgorithms())
        if (a != Algorithm::OPT && total[a] == bestTotal) {
            best += (ties++ ? ", " : "") + algorithmShort(a);
        }
    out << "\n  OPTIMAL is the lower bound (it needs to know the future).\n"
        << "  Best practical policy on this workload: " << best
        << (ties > 1 ? "  (tie)" : "") << "\n";
    if (csv) out << "  CSV written: " << csvPath << "\n";
}

void beladyDemo(const std::string& csvPath, std::ostream& out)
{
    const std::vector<int> refs = { 1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5 };
    out << "\n  ================ BELADY'S ANOMALY ================\n";
    printRefs(refs, out);
    out << "\n  Frames      FIFO      LRU      OPT\n  " << std::string(36, '-') << "\n";

    std::ofstream csv;
    if (!csvPath.empty()) { ensureParent(csvPath); csv.open(csvPath); if (csv) csv << "frames,FIFO,LRU,OPT\n"; }

    int prev = -1;
    for (int f = 1; f <= 7; ++f) {
        int fi = simulate(Algorithm::FIFO, refs, f).faults;
        int lr = simulate(Algorithm::LRU,  refs, f).faults;
        int op = simulate(Algorithm::OPT,  refs, f).faults;
        out << "  " << std::left << std::setw(8) << f << std::right << std::setw(8) << fi
            << std::setw(9) << lr << std::setw(9) << op
            << ((prev >= 0 && fi > prev) ? "   <-- FIFO faults went UP!" : "") << "\n";
        if (csv) csv << f << ',' << fi << ',' << lr << ',' << op << '\n';
        prev = fi;
    }
    out << "\n  FIFO: 3 frames -> 9 faults, but 4 frames -> 10 faults.\n"
        << "  LRU and OPTIMAL are 'stack algorithms': the pages kept with n frames\n"
        << "  are always a subset of those kept with n+1 frames, so they can never\n"
        << "  show the anomaly.\n";

    printGrid(Algorithm::FIFO, refs, 3, out);
    printGrid(Algorithm::FIFO, refs, 4, out);
}

void beladySearch(int trials, int length, int numPages, int maxFrames,
                  unsigned seed, std::ostream& out)
{
    std::map<Algorithm, int> found;
    std::vector<int> example;
    int exFrames = 0;
    for (int t = 0; t < trials; ++t) {
        auto refs = generateRefs(Pattern::Uniform, length, numPages, seed + t);
        for (Algorithm a : allAlgorithms()) {
            int prev = simulate(a, refs, 1).faults;
            for (int f = 2; f <= maxFrames; ++f) {
                int cur = simulate(a, refs, f).faults;
                if (cur > prev) {
                    ++found[a];
                    if (a == Algorithm::FIFO && example.empty()) { example = refs; exFrames = f; }
                    break;
                }
                prev = cur;
            }
        }
    }
    out << "\n  Searched " << trials << " random strings (length " << length
        << ", " << numPages << " pages, 1.." << maxFrames << " frames)\n"
        << "  Strings showing Belady's anomaly:\n";
    for (Algorithm a : allAlgorithms())
        out << "    " << std::left << std::setw(7) << algorithmShort(a) << found[a] << "\n";
    if (!example.empty()) {
        out << "  Example FIFO case (faults rise at " << exFrames << " frames):\n";
        printRefs(example, out);
    }
}

void tlbStudy(const MMUConfig& base, const std::vector<MemOp>& ops,
              const std::vector<int>& sizes, const std::string& csvPath,
              std::ostream& out)
{
    std::ofstream csv;
    if (!csvPath.empty()) { ensureParent(csvPath); csv.open(csvPath); if (csv) csv << "tlb_size,tlb_hit_rate,translation_ns,eat_ns\n"; }
    out << "\n  TLB size study (" << ops.size() << " addresses, " << base.numFrames
        << " frames, " << algorithmShort(base.alg) << ")\n"
        << "  'Translation' = average time WITHOUT page-fault service, i.e. the\n"
        << "  cost added by address translation alone. EAT includes the faults.\n\n"
        << "  TLB size   Hit rate   Translation (ns)   EAT (ns)\n  " << std::string(52, '-') << "\n";
    for (int s : sizes) {
        MMUConfig c = base;
        c.tlbSize = s;
        MMU mmu(c);
        MMUStats st = mmu.run(ops, nullptr);
        // average time if no access had faulted: TLB hit or page-table walk
        double trans = st.valid() ? (st.tlbHits * (c.tTlb + c.tMem) +
                       (st.valid() - st.tlbHits) * (c.tTlb + 2 * c.tMem)) / st.valid() : 0;
        out << "  " << std::left << std::setw(10) << s << std::right << std::fixed
            << std::setprecision(2) << std::setw(7) << st.tlbHitRate() * 100 << " %"
            << std::setw(17) << trans << std::setw(14) << st.eat() << "\n";
        out.unsetf(std::ios::fixed);
        if (csv) csv << s << ',' << st.tlbHitRate() << ',' << trans << ',' << st.eat() << '\n';
    }
}

void runAllExperiments(const std::string& dir, unsigned seed, std::ostream& out)
{
    const std::string d = dir.empty() ? "." : dir;
    std::filesystem::create_directories(d);

    // 1. Classic textbook string (Silberschatz, Ch. 10)
    const std::vector<int> textbook =
        { 7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1 };
    out << "\n### Experiment 1: textbook reference string\n";
    printRefs(textbook, out);
    compareAlgorithms(textbook, 1, 8, d + "/exp1_textbook.csv", out);

    // 2-4. Generated workloads: 1000 references over 20 pages
    struct W { Pattern p; std::string file; };
    const std::vector<W> work = {
        { Pattern::Uniform,  "exp2_uniform.csv"  },
        { Pattern::Locality, "exp3_locality.csv" },
        { Pattern::Loop,     "exp4_loop.csv"     } };
    int n = 2;
    for (const auto& w : work) {
        auto refs = generateRefs(w.p, 1000, 20, seed);
        out << "\n### Experiment " << n++ << ": " << patternName(w.p)
            << " workload (1000 references, 20 pages, seed " << seed << ")\n";
        compareAlgorithms(refs, 1, 20, d + "/" + w.file, out);
    }

    // 5. Belady's anomaly
    out << "\n### Experiment 5: Belady's anomaly\n";
    beladyDemo(d + "/exp5_belady.csv", out);
    beladySearch(2000, 30, 6, 6, seed, out);

    // 6. TLB size vs hit rate
    MMUConfig cfg;
    cfg.numPages = 64; cfg.numFrames = 32; cfg.pageSize = 256; cfg.alg = Algorithm::LRU;
    auto ops = generateAddresses(5000, cfg, seed);
    out << "\n### Experiment 6: TLB size vs hit rate\n";
    tlbStudy(cfg, ops, { 0, 1, 2, 4, 8, 16, 32, 64 }, d + "/exp6_tlb.csv", out);

    // 7. Running time of each algorithm (100 000 refs, 32 frames)
    out << "\n### Experiment 7: simulation time (100000 references, 64 pages, 32 frames)\n";
    auto big = generateRefs(Pattern::Locality, 100000, 64, seed);
    std::ofstream csv(d + "/exp7_time.csv");
    csv << "algorithm,ms,faults\n";
    for (Algorithm a : allAlgorithms()) {
        auto t0 = std::chrono::steady_clock::now();
        int faults = simulate(a, big, 32).faults;
        double ms = std::chrono::duration<double, std::milli>(
                        std::chrono::steady_clock::now() - t0).count();
        out << "  " << std::left << std::setw(7) << algorithmShort(a) << std::right
            << std::fixed << std::setprecision(2) << std::setw(10) << ms << " ms   "
            << faults << " faults\n";
        out.unsetf(std::ios::fixed);
        csv << algorithmShort(a) << ',' << ms << ',' << faults << '\n';
    }
    out << "\n  All CSV files written to: " << d << "/\n";
}

} // namespace vmsim
