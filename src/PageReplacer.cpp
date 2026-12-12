// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  PageReplacer.cpp
//  Implementation of the five page replacement policies.
// ============================================================================
#include "PageReplacer.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace vmsim {

// ------------------------------------------------------------ naming ------
const std::vector<Algorithm>& allAlgorithms()
{
    static const std::vector<Algorithm> v = {
        Algorithm::FIFO, Algorithm::LRU, Algorithm::OPT,
        Algorithm::CLOCK, Algorithm::LFU };
    return v;
}

std::string algorithmName(Algorithm a)
{
    switch (a) {
        case Algorithm::FIFO:  return "FIFO (First-In First-Out)";
        case Algorithm::LRU:   return "LRU (Least Recently Used)";
        case Algorithm::OPT:   return "OPTIMAL (Belady's MIN)";
        case Algorithm::CLOCK: return "CLOCK (Second Chance)";
        case Algorithm::LFU:   return "LFU (Least Frequently Used)";
    }
    return "?";
}

std::string algorithmShort(Algorithm a)
{
    switch (a) {
        case Algorithm::FIFO:  return "FIFO";
        case Algorithm::LRU:   return "LRU";
        case Algorithm::OPT:   return "OPT";
        case Algorithm::CLOCK: return "CLOCK";
        case Algorithm::LFU:   return "LFU";
    }
    return "?";
}

bool parseAlgorithm(const std::string& s, Algorithm& out)
{
    std::string u;
    for (char c : s) u += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    if (u == "FIFO")                     { out = Algorithm::FIFO;  return true; }
    if (u == "LRU")                      { out = Algorithm::LRU;   return true; }
    if (u == "OPT" || u == "OPTIMAL")    { out = Algorithm::OPT;   return true; }
    if (u == "CLOCK" || u == "SECOND")   { out = Algorithm::CLOCK; return true; }
    if (u == "LFU")                      { out = Algorithm::LFU;   return true; }
    return false;
}

// ------------------------------------------------------- base class -------
PageReplacer::PageReplacer(int numFrames)
{
    if (numFrames <= 0) throw std::invalid_argument("number of frames must be > 0");
    frames_.assign(numFrames, EMPTY);
}

int PageReplacer::findFrame(int page) const
{
    for (int i = 0; i < numFrames(); ++i)
        if (frames_[i] == page) return i;
    return EMPTY;
}

// The common algorithm for a single memory reference.
AccessResult PageReplacer::access(int page, const std::vector<int>& refs, std::size_t pos)
{
    AccessResult r;
    ++time_;

    int f = findFrame(page);
    if (f != EMPTY) {                       // ---------------- HIT --------
        r.hit = true;
        r.frame = f;
        onHit(f);
        return r;
    }

    // ------------------------------------------------------ PAGE FAULT ----
    f = findFrame(EMPTY);                   // any free frame?
    if (f == EMPTY) {                       // no -> must replace a page
        f = chooseVictim(refs, pos);
        r.victim = frames_[f];
    }
    frames_[f] = page;                      // "read page from disk"
    onLoad(f);
    r.frame = f;
    return r;
}

// ------------------------------------------------------------- FIFO -------
// Evict the page that has been resident for the longest time.
FifoReplacer::FifoReplacer(int n) : PageReplacer(n), loadedAt_(n, 0) {}

void FifoReplacer::onLoad(int f) { loadedAt_[f] = time_; }

int FifoReplacer::chooseVictim(const std::vector<int>&, std::size_t)
{
    return static_cast<int>(std::min_element(loadedAt_.begin(), loadedAt_.end())
                            - loadedAt_.begin());
}

// -------------------------------------------------------------- LRU -------
// Evict the page whose most recent use lies furthest in the past.
LruReplacer::LruReplacer(int n) : PageReplacer(n), lastUsed_(n, 0) {}

void LruReplacer::onHit(int f)  { lastUsed_[f] = time_; }
void LruReplacer::onLoad(int f) { lastUsed_[f] = time_; }

int LruReplacer::chooseVictim(const std::vector<int>&, std::size_t)
{
    return static_cast<int>(std::min_element(lastUsed_.begin(), lastUsed_.end())
                            - lastUsed_.begin());
}

// ---------------------------------------------------------- OPTIMAL -------
// Evict the page that will not be needed for the longest time in the future
// (a page that is never used again is the perfect victim). Gives the lowest
// possible number of faults but needs future knowledge, so it is used as a
// benchmark rather than in real operating systems.
OptimalReplacer::OptimalReplacer(int n) : PageReplacer(n), loadedAt_(n, 0) {}

void OptimalReplacer::onLoad(int f) { loadedAt_[f] = time_; }

int OptimalReplacer::chooseVictim(const std::vector<int>& refs, std::size_t pos)
{
    int  victim   = 0;
    std::size_t farthest = 0;
    for (int i = 0; i < numFrames(); ++i) {
        std::size_t next = refs.size();             // "never used again"
        for (std::size_t j = pos + 1; j < refs.size(); ++j)
            if (refs[j] == frames_[i]) { next = j; break; }

        if (i == 0 || next > farthest ||
            (next == farthest && loadedAt_[i] < loadedAt_[victim])) {
            farthest = next;
            victim   = i;
        }
    }
    return victim;
}

// ------------------------------------------------------------ CLOCK -------
// Frames form a circular list with a "hand". Each frame has a reference bit
// set to 1 whenever its page is used. On a fault the hand moves forward:
// a frame with bit 1 gets a second chance (bit cleared), the first frame
// with bit 0 is evicted. It approximates LRU cheaply in hardware.
ClockReplacer::ClockReplacer(int n) : PageReplacer(n), refBit_(n, 0) {}

void ClockReplacer::onHit(int f)  { refBit_[f] = 1; }

void ClockReplacer::onLoad(int f)
{
    refBit_[f] = 1;
    hand_ = (f + 1) % numFrames();          // hand moves past the new page
}

int ClockReplacer::chooseVictim(const std::vector<int>&, std::size_t)
{
    while (true) {
        if (refBit_[hand_] == 0) return hand_;  // onLoad advances the hand
        refBit_[hand_] = 0;                     // second chance
        hand_ = (hand_ + 1) % numFrames();
    }
}

// -------------------------------------------------------------- LFU -------
// Evict the page with the smallest reference count. Ties are broken by
// evicting the page that was loaded first (FIFO order).
LfuReplacer::LfuReplacer(int n) : PageReplacer(n), freq_(n, 0), loadedAt_(n, 0) {}

void LfuReplacer::onHit(int f)  { ++freq_[f]; }
void LfuReplacer::onLoad(int f) { freq_[f] = 1; loadedAt_[f] = time_; }

int LfuReplacer::chooseVictim(const std::vector<int>&, std::size_t)
{
    int v = 0;
    for (int i = 1; i < numFrames(); ++i)
        if (freq_[i] < freq_[v] ||
            (freq_[i] == freq_[v] && loadedAt_[i] < loadedAt_[v]))
            v = i;
    return v;
}

// ---------------------------------------------------------- factory -------
std::unique_ptr<PageReplacer> makeReplacer(Algorithm a, int numFrames)
{
    switch (a) {
        case Algorithm::FIFO:  return std::make_unique<FifoReplacer>(numFrames);
        case Algorithm::LRU:   return std::make_unique<LruReplacer>(numFrames);
        case Algorithm::OPT:   return std::make_unique<OptimalReplacer>(numFrames);
        case Algorithm::CLOCK: return std::make_unique<ClockReplacer>(numFrames);
        case Algorithm::LFU:   return std::make_unique<LfuReplacer>(numFrames);
    }
    throw std::invalid_argument("unknown algorithm");
}

} // namespace vmsim
