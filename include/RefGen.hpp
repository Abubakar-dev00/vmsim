// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  RefGen.hpp
//  Creating, reading and saving page reference strings.
// ============================================================================
#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace vmsim {

enum class Pattern {
    Uniform,    // every page equally likely (worst case, no locality)
    Locality,   // most references fall in a small, slowly moving window
    Loop        // program repeatedly scans an array bigger than memory
};

bool parsePattern(const std::string& s, Pattern& out);
std::string patternName(Pattern p);

// Generate `length` references over pages 0..numPages-1.
std::vector<int> generateRefs(Pattern p, int length, int numPages, unsigned seed);

// "7 0 1 2, 0 3" -> {7,0,1,2,0,3}. '#' starts a comment. Throws on bad input.
std::vector<int> parseRefString(const std::string& text);
std::vector<int> loadRefFile(const std::string& path);
void saveRefFile(const std::string& path, const std::vector<int>& refs);

void printRefs(const std::vector<int>& refs, std::ostream& out);

} // namespace vmsim
