// ============================================================================
//  Virtual Memory and Page Replacement Simulator   (OS Lab Project - B1)
//  Team: Abubakar (067), Arham (079), Ghazanfar (056)
//
//  RefGen.cpp
// ============================================================================
#include "RefGen.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <ostream>
#include <random>
#include <sstream>
#include <stdexcept>

namespace vmsim {

bool parsePattern(const std::string& s, Pattern& out)
{
    std::string l;
    for (char c : s) l += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (l == "uniform" || l == "random") { out = Pattern::Uniform;  return true; }
    if (l == "locality")                 { out = Pattern::Locality; return true; }
    if (l == "loop")                     { out = Pattern::Loop;     return true; }
    return false;
}

std::string patternName(Pattern p)
{
    switch (p) {
        case Pattern::Uniform:  return "uniform";
        case Pattern::Locality: return "locality";
        case Pattern::Loop:     return "loop";
    }
    return "?";
}

std::vector<int> generateRefs(Pattern p, int length, int numPages, unsigned seed)
{
    if (length <= 0 || numPages <= 0)
        throw std::invalid_argument("length and number of pages must be > 0");

    std::mt19937 rng(seed);                       // reproducible with a seed
    std::uniform_int_distribution<int> anyPage(0, numPages - 1);
    std::uniform_int_distribution<int> percent(0, 99);
    std::vector<int> refs;
    refs.reserve(length);

    switch (p) {
    case Pattern::Uniform:
        for (int i = 0; i < length; ++i) refs.push_back(anyPage(rng));
        break;

    case Pattern::Locality: {
        // 85 % of references go to a "working set" window of ~1/4 of the
        // pages; the window shifts every 30 references (a new program phase).
        int window = std::max(2, numPages / 4);
        std::uniform_int_distribution<int> inWindow(0, window - 1);
        int base = 0;
        for (int i = 0; i < length; ++i) {
            if (i > 0 && i % 30 == 0) base = (base + 1 + anyPage(rng) % 3) % numPages;
            if (percent(rng) < 85) refs.push_back((base + inWindow(rng)) % numPages);
            else                   refs.push_back(anyPage(rng));
        }
        break;
    }

    case Pattern::Loop:
        // 0 1 2 ... k-1 0 1 2 ... with k a bit larger than typical memory
        for (int i = 0; i < length; ++i) refs.push_back(i % numPages);
        break;
    }
    return refs;
}

std::vector<int> parseRefString(const std::string& text)
{
    std::vector<int> refs;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        auto hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream tok(line);
        std::string t;
        while (tok >> t) {
            if (!std::all_of(t.begin(), t.end(),
                             [](unsigned char c) { return std::isdigit(c); }))
                throw std::invalid_argument("invalid page number: '" + t + "'");
            refs.push_back(std::stoi(t));
        }
    }
    return refs;
}

std::vector<int> loadRefFile(const std::string& path)
{
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open file: " + path);
    std::stringstream ss;
    ss << in.rdbuf();
    return parseRefString(ss.str());
}

void saveRefFile(const std::string& path, const std::vector<int>& refs)
{
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write file: " + path);
    for (std::size_t i = 0; i < refs.size(); ++i)
        out << refs[i] << ((i + 1) % 20 == 0 ? '\n' : ' ');
    out << '\n';
}

void printRefs(const std::vector<int>& refs, std::ostream& out)
{
    out << "  Reference string (" << refs.size() << " references):\n  ";
    for (std::size_t i = 0; i < refs.size(); ++i) {
        out << refs[i] << ' ';
        if ((i + 1) % 30 == 0 && i + 1 < refs.size()) out << "\n  ";
    }
    out << '\n';
}

} // namespace vmsim
