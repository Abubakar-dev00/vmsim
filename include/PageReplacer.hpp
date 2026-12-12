// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  PageReplacer.hpp
//  Abstract base class for all page replacement policies + the five
//  concrete policies: FIFO, LRU, OPTIMAL, CLOCK (second chance) and LFU.
//
//  Design: "Template Method" pattern. The base class implements the common
//  logic of a memory reference (hit? free frame? evict?) in access(). Each
//  derived class only decides WHICH frame to evict (chooseVictim) and how
//  to update its own bookkeeping on a hit or a load.
// ============================================================================
#pragma once

#include <memory>
#include <string>
#include <vector>

namespace vmsim {

constexpr int EMPTY = -1;   // marks an empty frame

enum class Algorithm { FIFO, LRU, OPT, CLOCK, LFU };

// All algorithms, in display order.
const std::vector<Algorithm>& allAlgorithms();
std::string algorithmName(Algorithm a);        // "LRU (Least Recently Used)"
std::string algorithmShort(Algorithm a);       // "LRU"
bool parseAlgorithm(const std::string& s, Algorithm& out);

// Outcome of ONE memory reference.
struct AccessResult {
    bool hit    = false;   // page was already resident
    int  frame  = EMPTY;   // frame now holding the page
    int  victim = EMPTY;   // page that was evicted (EMPTY if none)
};

class PageReplacer {
public:
    explicit PageReplacer(int numFrames);
    virtual ~PageReplacer() = default;

    // Reference `page`. `refs` and `pos` (the full reference string and the
    // current index) are only needed by OPTIMAL, which looks into the future.
    AccessResult access(int page, const std::vector<int>& refs, std::size_t pos);

    const std::vector<int>& frames() const { return frames_; }
    int  numFrames() const { return static_cast<int>(frames_.size()); }
    int  findFrame(int page) const;            // EMPTY if not resident

    virtual Algorithm   kind() const = 0;
    std::string name()  const { return algorithmName(kind()); }

protected:
    // Called after a hit on frame `f`.
    virtual void onHit(int f) { (void)f; }
    // Called after `page` is loaded into frame `f`.
    virtual void onLoad(int f) { (void)f; }
    // Choose the frame to evict when memory is full.
    virtual int  chooseVictim(const std::vector<int>& refs, std::size_t pos) = 0;

    std::vector<int> frames_;   // frames_[i] = page in frame i, or EMPTY
    long             time_ = 0; // logical clock: one tick per reference
};

// ---------------------------------------------------------------- FIFO ----
class FifoReplacer : public PageReplacer {
public:
    explicit FifoReplacer(int n);
    Algorithm kind() const override { return Algorithm::FIFO; }
protected:
    void onLoad(int f) override;
    int  chooseVictim(const std::vector<int>&, std::size_t) override;
private:
    std::vector<long> loadedAt_;    // when each frame's page arrived
};

// ----------------------------------------------------------------- LRU ----
class LruReplacer : public PageReplacer {
public:
    explicit LruReplacer(int n);
    Algorithm kind() const override { return Algorithm::LRU; }
protected:
    void onHit(int f) override;
    void onLoad(int f) override;
    int  chooseVictim(const std::vector<int>&, std::size_t) override;
private:
    std::vector<long> lastUsed_;    // time of most recent reference
};

// ------------------------------------------------------------- OPTIMAL ----
class OptimalReplacer : public PageReplacer {
public:
    explicit OptimalReplacer(int n);
    Algorithm kind() const override { return Algorithm::OPT; }
protected:
    void onLoad(int f) override;
    int  chooseVictim(const std::vector<int>& refs, std::size_t pos) override;
private:
    std::vector<long> loadedAt_;    // tie-breaker: evict oldest first
};

// --------------------------------------------------------------- CLOCK ----
class ClockReplacer : public PageReplacer {
public:
    explicit ClockReplacer(int n);
    Algorithm kind() const override { return Algorithm::CLOCK; }
    int hand() const { return hand_; }
    const std::vector<int>& refBits() const { return refBit_; }
protected:
    void onHit(int f) override;
    void onLoad(int f) override;
    int  chooseVictim(const std::vector<int>&, std::size_t) override;
private:
    std::vector<int> refBit_;       // reference ("use") bit per frame
    int hand_ = 0;                  // clock hand
};

// ----------------------------------------------------------------- LFU ----
class LfuReplacer : public PageReplacer {
public:
    explicit LfuReplacer(int n);
    Algorithm kind() const override { return Algorithm::LFU; }
protected:
    void onHit(int f) override;
    void onLoad(int f) override;
    int  chooseVictim(const std::vector<int>&, std::size_t) override;
private:
    std::vector<long> freq_;        // reference count while resident
    std::vector<long> loadedAt_;    // tie-breaker: oldest first
};

// Factory: create the right policy object.
std::unique_ptr<PageReplacer> makeReplacer(Algorithm a, int numFrames);

} // namespace vmsim
