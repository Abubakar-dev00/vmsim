// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  MMU.hpp
//  Paging hardware model: logical address -> (page, offset) -> TLB ->
//  page table -> physical address, with demand paging. When a page is not
//  resident a PAGE FAULT occurs and the chosen replacement policy picks a
//  victim frame. The victim's page-table entry is marked invalid and its TLB
//  entry is flushed.
// ============================================================================
#pragma once

#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

#include "PageReplacer.hpp"

namespace vmsim {

struct MMUConfig {
    int pageSize   = 256;      // bytes per page (power of two)
    int numPages   = 64;       // pages in the virtual address space
    int numFrames  = 4;        // frames in physical memory
    int tlbSize    = 4;        // TLB entries (0 = no TLB)
    Algorithm alg  = Algorithm::LRU;
    double tMem    = 100.0;    // ns per memory access
    double tTlb    = 10.0;     // ns per TLB lookup
    double tFault  = 8e6;      // ns to service a page fault (8 ms disk)
};

struct PageTableEntry {
    int  frame = EMPTY;
    bool valid = false;        // present bit
    bool dirty = false;        // set on a write (shown in the table)
    bool referenced = false;
};

struct TlbEntry {
    int  page = EMPTY;
    int  frame = EMPTY;
    bool valid = false;
    long lastUsed = 0;         // TLB itself uses LRU replacement
};

struct MemOp {                 // one memory operation from a trace file
    long address = 0;
    bool write = false;        // 'W' in the trace, 'R' (default) otherwise
};

struct MMUStats {
    int total = 0, invalid = 0, tlbHits = 0, ptHits = 0, faults = 0,
        evictions = 0, dirtyWritebacks = 0;
    double totalTimeNs = 0;
    int valid() const { return total - invalid; }
    double tlbHitRate() const { return valid() ? double(tlbHits) / valid() : 0; }
    double faultRate()  const { return valid() ? double(faults)  / valid() : 0; }
    double eat()        const { return valid() ? totalTimeNs / valid() : 0; }
};

class MMU {
public:
    explicit MMU(const MMUConfig& cfg);

    // Translate every operation; when `out` is non-null print a trace.
    MMUStats run(const std::vector<MemOp>& ops, std::ostream* out);

    void printPageTable(std::ostream& out) const;
    void printTlb(std::ostream& out) const;
    static void printStats(const MMUConfig& cfg, const MMUStats& s, std::ostream& out);

private:
    int  tlbLookup(int page, long now);
    void tlbInsert(int page, int frame, long now);
    void tlbInvalidate(int page);

    MMUConfig cfg_;
    std::vector<PageTableEntry> pageTable_;
    std::vector<TlbEntry> tlb_;
    std::unique_ptr<PageReplacer> memory_;
};

// Trace file: one operation per line, "0x1A3F" or "R 6720" or "W 0x200".
std::vector<MemOp> loadAddressFile(const std::string& path);
std::vector<MemOp> generateAddresses(int count, const MMUConfig& cfg, unsigned seed);

} // namespace vmsim
