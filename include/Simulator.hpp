// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  Simulator.hpp
//  Runs a whole reference string through one policy, collects statistics
//  and (optionally) prints a step-by-step trace.
// ============================================================================
#pragma once

#include <iosfwd>
#include <string>
#include <vector>

#include "PageReplacer.hpp"

namespace vmsim {

struct SimResult {
    Algorithm alg     = Algorithm::FIFO;
    int  frames       = 0;
    int  references   = 0;
    int  faults       = 0;
    int  hits         = 0;
    int  replacements = 0;   // faults that evicted a page
    double faultRate() const { return references ? double(faults) / references : 0.0; }
    double hitRatio()  const { return references ? double(hits)   / references : 0.0; }
};

// Simulate `refs` with `numFrames` frames using policy `alg`.
// If `trace` is non-null a step-by-step table is written to it.
SimResult simulate(Algorithm alg, const std::vector<int>& refs, int numFrames,
                   std::ostream* trace = nullptr);

// Textbook-style grid (columns = references, rows = frames). Best for
// short strings (<= 30 references).
void printGrid(Algorithm alg, const std::vector<int>& refs, int numFrames,
               std::ostream& out);

void printSummary(const SimResult& r, std::ostream& out);

} // namespace vmsim
