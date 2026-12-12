// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  Experiments.hpp
//  Comparison of all policies across frame counts, Belady's anomaly, TLB
//  size study and the full experiment suite that produces CSVs for graphs.
// ============================================================================
#pragma once

#include <iosfwd>
#include <string>
#include <vector>

#include "MMU.hpp"

namespace vmsim {

// Page faults of every algorithm for frames fmin..fmax. Writes a CSV
// (frames,FIFO,LRU,OPT,CLOCK,LFU) when csvPath is not empty.
void compareAlgorithms(const std::vector<int>& refs, int fmin, int fmax,
                       const std::string& csvPath, std::ostream& out);

// Shows that FIFO can produce MORE faults with MORE frames.
void beladyDemo(const std::string& csvPath, std::ostream& out);

// Search random strings for further Belady cases (how common is it?).
void beladySearch(int trials, int length, int numPages, int maxFrames,
                  unsigned seed, std::ostream& out);

// TLB hit rate and EAT for different TLB sizes.
void tlbStudy(const MMUConfig& base, const std::vector<MemOp>& ops,
              const std::vector<int>& sizes, const std::string& csvPath,
              std::ostream& out);

// Run everything and put CSV files into `dir` (used for the report graphs).
void runAllExperiments(const std::string& dir, unsigned seed, std::ostream& out);

} // namespace vmsim
