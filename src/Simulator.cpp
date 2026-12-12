// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  Simulator.cpp
// ============================================================================
#include "Simulator.hpp"

#include <algorithm>
#include <iomanip>
#include <ostream>
#include <sstream>

namespace vmsim {

static std::string framesToString(const std::vector<int>& frames, int justLoaded)
{
    std::ostringstream s;
    for (int i = 0; i < static_cast<int>(frames.size()); ++i) {
        std::string cell = frames[i] == EMPTY ? "-" : std::to_string(frames[i]);
        if (i == justLoaded) cell = "[" + cell + "]";
        s << std::setw(5) << cell;
    }
    return s.str();
}

SimResult simulate(Algorithm alg, const std::vector<int>& refs, int numFrames,
                   std::ostream* trace)
{
    auto mem = makeReplacer(alg, numFrames);
    SimResult r;
    r.alg = alg;
    r.frames = numFrames;
    r.references = static_cast<int>(refs.size());

    const int frameWidth = std::max(numFrames * 5, 10);
    if (trace) {
        *trace << "\n  Algorithm : " << algorithmName(alg)
               << "\n  Frames    : " << numFrames << "\n\n"
               << "  " << std::left << std::setw(6) << "Step" << std::setw(6) << "Page"
               << std::setw(frameWidth) << "Frames" << "  "
               << std::setw(7) << "Result" << "Evicted\n"
               << "  " << std::string(6 + 6 + frameWidth + 2 + 7 + 7, '-') << "\n";
    }

    for (std::size_t i = 0; i < refs.size(); ++i) {
        AccessResult a = mem->access(refs[i], refs, i);
        if (a.hit) ++r.hits; else ++r.faults;
        if (a.victim != EMPTY) ++r.replacements;

        if (trace) {
            *trace << "  " << std::left << std::setw(6) << (i + 1) << std::setw(6) << refs[i]
                   << std::right << std::setw(frameWidth)
                   << framesToString(mem->frames(), a.hit ? -1 : a.frame)
                   << "  " << std::left << std::setw(7) << (a.hit ? "HIT" : "FAULT")
                   << (a.victim != EMPTY ? std::to_string(a.victim) : "-") << "\n";
        }
    }
    if (trace) {
        *trace << "  " << std::string(6 + 6 + frameWidth + 2 + 7 + 7, '-') << "\n"
               << "  ([x] = page just loaded into that frame)\n";
        printSummary(r, *trace);
    }
    return r;
}

void printGrid(Algorithm alg, const std::vector<int>& refs, int numFrames,
               std::ostream& out)
{
    auto mem = makeReplacer(alg, numFrames);
    std::vector<std::vector<int>> snap;   // frames after every reference
    std::vector<char> mark;               // 'F' fault, ' ' hit
    for (std::size_t i = 0; i < refs.size(); ++i) {
        AccessResult a = mem->access(refs[i], refs, i);
        snap.push_back(mem->frames());
        mark.push_back(a.hit ? ' ' : 'F');
    }

    out << "\n  " << algorithmName(alg) << " with " << numFrames << " frames\n";
    out << "  Ref    |";
    for (int p : refs) out << std::setw(3) << p;
    out << "\n  " << std::string(9 + 3 * refs.size(), '-') << "\n";
    for (int f = 0; f < numFrames; ++f) {
        out << "  Frame " << f << "|";
        for (std::size_t i = 0; i < refs.size(); ++i) {
            int v = snap[i][f];
            out << std::setw(3) << (v == EMPTY ? std::string(".") : std::to_string(v));
        }
        out << "\n";
    }
    out << "  " << std::string(9 + 3 * refs.size(), '-') << "\n  Fault  |";
    int faults = 0;
    for (char c : mark) { out << std::setw(3) << c; if (c == 'F') ++faults; }
    out << "\n  Total page faults = " << faults << "\n";
}

void printSummary(const SimResult& r, std::ostream& out)
{
    out << std::fixed << std::setprecision(2)
        << "  Page faults  : " << r.faults << "\n"
        << "  Page hits    : " << r.hits << "\n"
        << "  Replacements : " << r.replacements << "\n"
        << "  Fault rate   : " << r.faultRate() * 100 << " %\n"
        << "  Hit ratio    : " << r.hitRatio() * 100 << " %\n";
    out.unsetf(std::ios::fixed);
}

} // namespace vmsim
