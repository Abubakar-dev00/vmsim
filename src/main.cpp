// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  main.cpp
//  Command-line interface and interactive menu.
//
//      ./vmsim                 -> interactive menu
//      ./vmsim help            -> list of commands
// ============================================================================
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "Experiments.hpp"
#include "MMU.hpp"
#include "PageReplacer.hpp"
#include "RefGen.hpp"
#include "Simulator.hpp"

using namespace vmsim;

namespace {

void banner()
{
    std::cout <<
"\n  +------------------------------------------------------------------+\n"
"  |      VIRTUAL MEMORY & PAGE REPLACEMENT SIMULATOR   (OS Lab B1)    |\n"
"  |------------------------------------------------------------------|\n"
"  |  Abubakar (067)          Arham (079)          Ghazanfar (056)     |\n"
"  +------------------------------------------------------------------+\n";
}

void usage()
{
    std::cout << R"(
Usage: ./vmsim [command] [options]

Commands:
  (none)        interactive menu
  run           simulate ONE algorithm, step-by-step trace
  compare       page faults of ALL algorithms for a range of frame counts
  belady        Belady's anomaly demonstration (FIFO)
  mmu           address translation with page table + TLB
  tlb           TLB-size vs hit-rate study
  gen           generate a reference string file
  experiments   run the full experiment suite (CSV files for the graphs)
  help          this text

Reference string input (run / compare):
  -r "7 0 1 2 0 3"       string on the command line
  -i FILE                read from a file
  -g PATTERN             generate: uniform | locality | loop
     -n LEN  -p PAGES  -s SEED

Options:
  -a ALG          FIFO | LRU | OPT | CLOCK | LFU  (run, mmu; default LRU)
  -f N            number of frames (default 3)
  --fmin N --fmax N   frame range for compare (default 1..10)
  -o FILE         output file (CSV for compare/belady/tlb, refs for gen)
  -d DIR          output directory for experiments (default results)
  --grid          textbook-style grid instead of the step table (run)
  -q              quiet: summary only
  MMU: --page-size B (256)  --pages P (64)  --tlb T (4)  -n COUNT
       -i ADDR_FILE  (lines like "0x1A3F", "R 6720", "W 512")

Examples:
  ./vmsim run -a LRU -f 3 -r "7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1"
  ./vmsim compare -i tests/data/textbook.txt --fmax 8 -o results/cmp.csv
  ./vmsim compare -g locality -n 1000 -p 20 -s 42 --fmax 20
  ./vmsim belady
  ./vmsim mmu -i tests/data/addresses.txt -f 4 --tlb 2 -a FIFO
  ./vmsim experiments -d results
)";
}

// Simple "-x value" / "--long value" parser. Flags listed in `noValue`
// take no argument.
std::map<std::string, std::string> parseArgs(int argc, char** argv, int start)
{
    static const std::set<std::string> noValue = { "-q", "--grid", "-h", "--help" };
    std::map<std::string, std::string> o;
    for (int i = start; i < argc; ++i) {
        std::string k = argv[i];
        if (k.empty() || k[0] != '-') throw std::invalid_argument("unexpected argument: " + k);
        if (noValue.count(k)) { o[k] = "1"; continue; }
        if (i + 1 >= argc) throw std::invalid_argument("missing value for " + k);
        o[k] = argv[++i];
    }
    return o;
}

int getInt(const std::map<std::string, std::string>& o, const std::string& k, int def)
{
    auto it = o.find(k);
    if (it == o.end()) return def;
    try { return std::stoi(it->second); }
    catch (...) { throw std::invalid_argument("option " + k + " needs a number"); }
}

std::string getStr(const std::map<std::string, std::string>& o, const std::string& k,
                   const std::string& def = "")
{
    auto it = o.find(k);
    return it == o.end() ? def : it->second;
}

Algorithm getAlg(const std::map<std::string, std::string>& o, Algorithm def)
{
    auto it = o.find("-a");
    if (it == o.end()) return def;
    Algorithm a;
    if (!parseAlgorithm(it->second, a))
        throw std::invalid_argument("unknown algorithm '" + it->second + "'");
    return a;
}

std::vector<int> getRefs(const std::map<std::string, std::string>& o)
{
    if (o.count("-r")) return parseRefString(o.at("-r"));
    if (o.count("-i")) return loadRefFile(o.at("-i"));
    if (o.count("-g")) {
        Pattern p;
        if (!parsePattern(o.at("-g"), p))
            throw std::invalid_argument("unknown pattern '" + o.at("-g") + "'");
        return generateRefs(p, getInt(o, "-n", 50), getInt(o, "-p", 10),
                            static_cast<unsigned>(getInt(o, "-s", 1)));
    }
    // default: classic textbook string
    return { 7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1 };
}

MMUConfig getMMUConfig(const std::map<std::string, std::string>& o)
{
    MMUConfig c;
    c.pageSize  = getInt(o, "--page-size", c.pageSize);
    c.numPages  = getInt(o, "--pages", c.numPages);
    c.numFrames = getInt(o, "-f", c.numFrames);
    c.tlbSize   = getInt(o, "--tlb", c.tlbSize);
    c.alg       = getAlg(o, c.alg);
    return c;
}

// ------------------------------------------------------ commands ----------
int cmdRun(const std::map<std::string, std::string>& o)
{
    auto refs = getRefs(o);
    if (refs.empty()) throw std::invalid_argument("reference string is empty");
    Algorithm a = getAlg(o, Algorithm::LRU);
    int f = getInt(o, "-f", 3);
    printRefs(refs, std::cout);
    if (o.count("-q")) {
        SimResult r = simulate(a, refs, f);
        std::cout << "\n  " << algorithmName(a) << ", " << f << " frames\n";
        printSummary(r, std::cout);
    } else if (o.count("--grid")) {
        printGrid(a, refs, f, std::cout);
    } else {
        simulate(a, refs, f, &std::cout);
    }
    return 0;
}

int cmdCompare(const std::map<std::string, std::string>& o)
{
    auto refs = getRefs(o);
    if (refs.empty()) throw std::invalid_argument("reference string is empty");
    int fmin = getInt(o, "--fmin", 1), fmax = getInt(o, "--fmax", 10);
    if (fmin < 1 || fmax < fmin) throw std::invalid_argument("bad frame range");
    printRefs(refs, std::cout);
    compareAlgorithms(refs, fmin, fmax, getStr(o, "-o"), std::cout);
    return 0;
}

int cmdMMU(const std::map<std::string, std::string>& o)
{
    MMUConfig c = getMMUConfig(o);
    std::vector<MemOp> ops = o.count("-i")
        ? loadAddressFile(o.at("-i"))
        : generateAddresses(getInt(o, "-n", 30), c, static_cast<unsigned>(getInt(o, "-s", 1)));

    std::cout << "\n  Page size " << c.pageSize << " B, " << c.numPages << " virtual pages ("
              << static_cast<long>(c.pageSize) * c.numPages << " B logical space), "
              << c.numFrames << " frames (" << static_cast<long>(c.pageSize) * c.numFrames
              << " B physical), TLB " << c.tlbSize << " entries, policy "
              << algorithmName(c.alg) << "\n";
    MMU mmu(c);
    MMUStats s = mmu.run(ops, o.count("-q") ? nullptr : &std::cout);
    mmu.printPageTable(std::cout);
    mmu.printTlb(std::cout);
    MMU::printStats(c, s, std::cout);
    return 0;
}

int cmdTlb(const std::map<std::string, std::string>& o)
{
    MMUConfig c = getMMUConfig(o);
    if (!o.count("-f")) c.numFrames = 32;
    std::vector<MemOp> ops = o.count("-i")
        ? loadAddressFile(o.at("-i"))
        : generateAddresses(getInt(o, "-n", 5000), c, static_cast<unsigned>(getInt(o, "-s", 1)));
    tlbStudy(c, ops, { 0, 1, 2, 4, 8, 16, 32, 64 }, getStr(o, "-o"), std::cout);
    return 0;
}

int cmdGen(const std::map<std::string, std::string>& o)
{
    std::map<std::string, std::string> o2 = o;
    if (!o2.count("-g")) o2["-g"] = "locality";
    auto refs = getRefs(o2);
    std::string out = getStr(o, "-o");
    if (out.empty()) printRefs(refs, std::cout);
    else { saveRefFile(out, refs); std::cout << "  Saved " << refs.size() << " references to " << out << "\n"; }
    return 0;
}

// ------------------------------------------------- interactive menu -------
int readInt(const std::string& prompt, int lo, int hi)
{
    while (true) {
        std::cout << prompt;
        int v;
        if (std::cin >> v && v >= lo && v <= hi) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return v;
        }
        if (std::cin.eof()) std::exit(0);
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  Please enter a number between " << lo << " and " << hi << ".\n";
    }
}

std::vector<int> askRefs()
{
    std::cout << "\n  Reference string source:\n"
                 "   1. Type it in\n   2. Load from file\n"
                 "   3. Generate (uniform / locality / loop)\n   4. Textbook example\n";
    int c = readInt("  Choice: ", 1, 4);
    while (true) {
        try {
            if (c == 1) {
                std::cout << "  Pages separated by spaces: ";
                std::string line; std::getline(std::cin, line);
                auto r = parseRefString(line);
                if (!r.empty()) return r;
                std::cout << "  Empty string, try again.\n";
            } else if (c == 2) {
                std::cout << "  File path: ";
                std::string p; std::getline(std::cin, p);
                return loadRefFile(p);
            } else if (c == 3) {
                int pt = readInt("  Pattern 1=uniform 2=locality 3=loop: ", 1, 3);
                int n  = readInt("  Length (1-100000): ", 1, 100000);
                int p  = readInt("  Number of distinct pages (1-1000): ", 1, 1000);
                int s  = readInt("  Random seed: ", 0, 1000000);
                Pattern pat = pt == 1 ? Pattern::Uniform : pt == 2 ? Pattern::Locality : Pattern::Loop;
                return generateRefs(pat, n, p, static_cast<unsigned>(s));
            } else {
                return { 7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1 };
            }
        } catch (const std::exception& e) {
            std::cout << "  Error: " << e.what() << "\n";
            if (c == 2) return askRefs();
        }
    }
}

Algorithm askAlg()
{
    std::cout << "\n  Algorithms:\n";
    int i = 1;
    for (Algorithm a : allAlgorithms()) std::cout << "   " << i++ << ". " << algorithmName(a) << "\n";
    return allAlgorithms()[readInt("  Choice: ", 1, 5) - 1];
}

void pause()
{
    std::cout << "\n  Press ENTER to return to the menu...";
    std::string s; std::getline(std::cin, s);
}

int menu()
{
    while (true) {
        banner();
        std::cout << "\n   1. Simulate one algorithm (step-by-step)\n"
                     "   2. Simulate one algorithm (textbook grid)\n"
                     "   3. Compare all algorithms\n"
                     "   4. Belady's anomaly demo\n"
                     "   5. Address translation (page table + TLB)\n"
                     "   6. TLB size study\n"
                     "   7. Run all experiments (CSV for graphs)\n"
                     "   0. Exit\n";
        int c = readInt("\n  Select: ", 0, 7);
        try {
            switch (c) {
            case 0: std::cout << "  Goodbye!\n"; return 0;
            case 1: case 2: {
                auto refs = askRefs();
                Algorithm a = askAlg();
                int f = readInt("  Number of frames (1-64): ", 1, 64);
                printRefs(refs, std::cout);
                if (c == 1) simulate(a, refs, f, &std::cout);
                else        printGrid(a, refs, f, std::cout);
                break;
            }
            case 3: {
                auto refs = askRefs();
                int lo = readInt("  Minimum frames: ", 1, 64);
                int hi = readInt("  Maximum frames: ", lo, 64);
                printRefs(refs, std::cout);
                compareAlgorithms(refs, lo, hi, "results/menu_compare.csv", std::cout);
                break;
            }
            case 4: beladyDemo("", std::cout); break;
            case 5: {
                MMUConfig cfg;
                cfg.pageSize  = readInt("  Page size in bytes (e.g. 256): ", 1, 1 << 20);
                cfg.numPages  = readInt("  Number of virtual pages (e.g. 64): ", 1, 100000);
                cfg.numFrames = readInt("  Number of physical frames (e.g. 4): ", 1, 1024);
                cfg.tlbSize   = readInt("  TLB entries (0 = none): ", 0, 256);
                cfg.alg = askAlg();
                std::cout << "  Address file path (empty = generate 30 addresses): ";
                std::string p; std::getline(std::cin, p);
                auto ops = p.empty() ? generateAddresses(30, cfg, 1) : loadAddressFile(p);
                MMU mmu(cfg);
                MMUStats s = mmu.run(ops, &std::cout);
                mmu.printPageTable(std::cout);
                mmu.printTlb(std::cout);
                MMU::printStats(cfg, s, std::cout);
                break;
            }
            case 6: {
                MMUConfig cfg; cfg.numFrames = 32;
                tlbStudy(cfg, generateAddresses(5000, cfg, 1), { 0, 1, 2, 4, 8, 16, 32, 64 }, "", std::cout);
                break;
            }
            case 7: runAllExperiments("results", 42, std::cout); break;
            }
        } catch (const std::exception& e) {
            std::cout << "  Error: " << e.what() << "\n";
        }
        pause();
    }
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 2) return menu();

    const std::string cmd = argv[1];
    try {
        auto o = parseArgs(argc, argv, 2);
        if (cmd == "help" || cmd == "-h" || cmd == "--help" || o.count("-h")) { usage(); return 0; }
        if (cmd == "run")         return cmdRun(o);
        if (cmd == "compare")     return cmdCompare(o);
        if (cmd == "belady")      { beladyDemo(getStr(o, "-o"), std::cout); return 0; }
        if (cmd == "mmu")         return cmdMMU(o);
        if (cmd == "tlb")         return cmdTlb(o);
        if (cmd == "gen")         return cmdGen(o);
        if (cmd == "experiments") {
            runAllExperiments(getStr(o, "-d", "results"),
                              static_cast<unsigned>(getInt(o, "-s", 42)), std::cout);
            return 0;
        }
        std::cerr << "Unknown command '" << cmd << "'. Try: ./vmsim help\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
