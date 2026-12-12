// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  MMU.cpp
// ============================================================================
#include "MMU.hpp"

#include <cctype>
#include <fstream>
#include <algorithm>
#include <iomanip>
#include <ostream>
#include <random>
#include <sstream>
#include <stdexcept>

#include "RefGen.hpp"

namespace vmsim {

MMU::MMU(const MMUConfig& cfg)
    : cfg_(cfg), pageTable_(cfg.numPages), tlb_(std::max(cfg.tlbSize, 0)),
      memory_(makeReplacer(cfg.alg, cfg.numFrames))
{
    if (cfg.pageSize <= 0 || cfg.numPages <= 0)
        throw std::invalid_argument("page size and number of pages must be > 0");
}

// ------------------------------------------------------------- TLB --------
int MMU::tlbLookup(int page, long now)
{
    for (auto& e : tlb_)
        if (e.valid && e.page == page) { e.lastUsed = now; return e.frame; }
    return EMPTY;
}

void MMU::tlbInsert(int page, int frame, long now)
{
    if (tlb_.empty()) return;
    std::size_t v = 0;
    for (std::size_t i = 0; i < tlb_.size(); ++i) {
        if (!tlb_[i].valid) { v = i; break; }          // free slot first
        if (tlb_[i].lastUsed < tlb_[v].lastUsed) v = i;  // else LRU entry
    }
    tlb_[v] = TlbEntry{ page, frame, true, now };
}

void MMU::tlbInvalidate(int page)
{
    for (auto& e : tlb_)
        if (e.valid && e.page == page) e.valid = false;
}

// ------------------------------------------------------ translation -------
MMUStats MMU::run(const std::vector<MemOp>& ops, std::ostream* out)
{
    MMUStats s;
    s.total = static_cast<int>(ops.size());
    const long limit = static_cast<long>(cfg_.pageSize) * cfg_.numPages;

    // Page numbers in advance: needed only by the OPTIMAL policy.
    std::vector<int> pages;
    for (const auto& op : ops)
        pages.push_back(op.address >= 0 && op.address < limit
                            ? static_cast<int>(op.address / cfg_.pageSize) : EMPTY);

    if (out) {
        *out << "\n  " << std::left << std::setw(5) << "No" << std::setw(4) << "Op"
             << std::setw(10) << "Logical" << std::setw(6) << "Page"
             << std::setw(8) << "Offset" << std::setw(12) << "Result"
             << std::setw(7) << "Frame" << std::setw(10) << "Physical" << "Evicted\n"
             << "  " << std::string(70, '-') << "\n";
    }

    for (std::size_t i = 0; i < ops.size(); ++i) {
        const MemOp& op = ops[i];
        const long now = static_cast<long>(i) + 1;

        if (pages[i] == EMPTY) {                      // outside address space
            ++s.invalid;
            if (out)
                *out << "  " << std::left << std::setw(5) << (i + 1)
                     << std::setw(4) << (op.write ? "W" : "R")
                     << std::setw(10) << op.address
                     << "-> INVALID ADDRESS (segmentation fault, process would be killed)\n";
            continue;
        }

        const int page   = pages[i];
        const int offset = static_cast<int>(op.address % cfg_.pageSize);
        int frame = tlb_.empty() ? EMPTY : tlbLookup(page, now);
        std::string result;
        int victim = EMPTY;

        if (frame != EMPTY) {                          // 1) TLB hit
            ++s.tlbHits;
            result = "TLB hit";
            memory_->access(page, pages, i);           // update LRU / ref bits
            s.totalTimeNs += cfg_.tTlb + cfg_.tMem;
        } else if (pageTable_[page].valid) {           // 2) page-table hit
            ++s.ptHits;
            result = "PT hit";
            frame = pageTable_[page].frame;
            memory_->access(page, pages, i);
            tlbInsert(page, frame, now);
            s.totalTimeNs += cfg_.tTlb + 2 * cfg_.tMem;
        } else {                                       // 3) PAGE FAULT
            ++s.faults;
            result = "PAGE FAULT";
            AccessResult a = memory_->access(page, pages, i);
            if (a.victim != EMPTY) {
                victim = a.victim;
                ++s.evictions;
                if (pageTable_[victim].dirty) ++s.dirtyWritebacks;   // write to disk
                pageTable_[victim] = PageTableEntry{};               // invalid now
                tlbInvalidate(victim);
            }
            frame = a.frame;
            pageTable_[page].frame = frame;
            pageTable_[page].valid = true;
            tlbInsert(page, frame, now);
            s.totalTimeNs += cfg_.tTlb + 2 * cfg_.tMem + cfg_.tFault;
        }
        pageTable_[page].referenced = true;
        if (op.write) pageTable_[page].dirty = true;

        if (out) {
            long physical = static_cast<long>(frame) * cfg_.pageSize + offset;
            *out << "  " << std::left << std::setw(5) << (i + 1)
                 << std::setw(4) << (op.write ? "W" : "R")
                 << std::setw(10) << op.address << std::setw(6) << page
                 << std::setw(8) << offset << std::setw(12) << result
                 << std::setw(7) << frame << std::setw(10) << physical
                 << (victim != EMPTY ? "page " + std::to_string(victim) : "-") << "\n";
        }
    }
    if (out) *out << "  " << std::string(70, '-') << "\n";
    return s;
}

void MMU::printPageTable(std::ostream& out) const
{
    out << "\n  Page table (resident pages only):\n"
        << "    Page  Frame  Valid  Dirty  Ref\n";
    for (int p = 0; p < cfg_.numPages; ++p) {
        const auto& e = pageTable_[p];
        if (!e.valid) continue;
        out << "    " << std::left << std::setw(6) << p << std::setw(7) << e.frame
            << std::setw(7) << 1 << std::setw(7) << e.dirty << e.referenced << "\n";
    }
}

void MMU::printTlb(std::ostream& out) const
{
    if (tlb_.empty()) return;
    out << "\n  TLB contents:\n    Slot  Page  Frame\n";
    for (std::size_t i = 0; i < tlb_.size(); ++i) {
        out << "    " << std::left << std::setw(6) << i;
        if (tlb_[i].valid) out << std::setw(6) << tlb_[i].page << tlb_[i].frame << "\n";
        else               out << std::setw(6) << "-" << "-\n";
    }
}

void MMU::printStats(const MMUConfig& c, const MMUStats& s, std::ostream& out)
{
    out << std::fixed << std::setprecision(2)
        << "\n  ---------------- MMU statistics ----------------\n"
        << "  Addresses translated : " << s.total << " (" << s.invalid << " invalid)\n"
        << "  TLB hits             : " << s.tlbHits << "\n"
        << "  Page-table hits      : " << s.ptHits << "\n"
        << "  Page faults          : " << s.faults << "\n"
        << "  Pages evicted        : " << s.evictions
        << " (" << s.dirtyWritebacks << " dirty, written back to disk)\n"
        << "  TLB hit rate         : " << s.tlbHitRate() * 100 << " %\n"
        << "  Page-fault rate      : " << s.faultRate() * 100 << " %\n"
        << "\n  Timing model: TLB " << c.tTlb << " ns, memory " << c.tMem
        << " ns, fault service " << c.tFault << " ns\n"
        << "    TLB hit  = t_tlb + t_mem             = " << c.tTlb + c.tMem << " ns\n"
        << "    TLB miss = t_tlb + 2 t_mem           = " << c.tTlb + 2 * c.tMem << " ns\n"
        << "    Fault    = t_tlb + 2 t_mem + t_fault = " << c.tTlb + 2 * c.tMem + c.tFault << " ns\n"
        << "  Effective Access Time (EAT) = " << s.eat() << " ns\n";
    out.unsetf(std::ios::fixed);
}

// ------------------------------------------------------- input files ------
std::vector<MemOp> loadAddressFile(const std::string& path)
{
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open file: " + path);
    std::vector<MemOp> ops;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        auto hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);
        std::istringstream ss(line);
        std::string a, b;
        if (!(ss >> a)) continue;                     // blank line
        MemOp op;
        if ((a == "R" || a == "r" || a == "W" || a == "w") && (ss >> b)) {
            op.write = (a == "W" || a == "w");
            a = b;
        }
        try {
            std::size_t used = 0;
            op.address = std::stol(a, &used, 0);      // base 0: accepts 0x..
            if (used != a.size()) throw std::invalid_argument(a);
        } catch (...) {
            throw std::runtime_error(path + ":" + std::to_string(lineNo) +
                                     ": bad address '" + a + "'");
        }
        ops.push_back(op);
    }
    return ops;
}

std::vector<MemOp> generateAddresses(int count, const MMUConfig& cfg, unsigned seed)
{
    // Page numbers follow the locality pattern. Real programs touch several
    // nearby bytes on each visit to a page (instructions, array elements),
    // so every page visit produces a short "burst" of 1-8 sequential
    // addresses inside that page. 30 % of the operations are writes.
    if (count <= 0) return {};
    std::vector<int> pages = generateRefs(Pattern::Locality, count, cfg.numPages, seed);
    std::mt19937 rng(seed + 7);
    std::uniform_int_distribution<int> off(0, cfg.pageSize - 1);
    std::uniform_int_distribution<int> burst(1, 8);
    std::uniform_int_distribution<int> pct(0, 99);
    const int step = std::max(1, cfg.pageSize / 16);
    std::vector<MemOp> ops;
    for (std::size_t i = 0; ops.size() < static_cast<std::size_t>(count); ++i) {
        long base = static_cast<long>(pages[i % pages.size()]) * cfg.pageSize;
        int o = off(rng);
        for (int k = burst(rng); k > 0 && ops.size() < static_cast<std::size_t>(count); --k) {
            ops.push_back(MemOp{ base + o, pct(rng) < 30 });
            o = (o + step) % cfg.pageSize;          // stay inside the page
        }
    }
    return ops;
}

} // namespace vmsim
