# Virtual Memory and Page Replacement Simulator

**Operating Systems Lab – Semester Project B1** (5th Semester, Department of Software Engineering)

| Member     | Roll No. |
|------------|----------|
| Abubakar   | 067      |
| Arham      | 079      |
| Ghazanfar  | 056      |

A C++17 command-line simulator of demand paging. It implements five page
replacement algorithms (**FIFO, LRU, OPTIMAL, CLOCK, LFU**), generates and
loads page reference strings, counts page faults, compares the algorithms over
different frame counts, demonstrates **Belady's anomaly**, and simulates the
**MMU** (logical → physical address translation with a page table and a TLB).
Graphs are drawn from the CSV results with a small Python/matplotlib script.

---

## 1. Requirements (Ubuntu)

```bash
sudo apt update
sudo apt install -y build-essential git python3-matplotlib
# optional tools: valgrind gdb
```

Tested with g++ 13.3 on Ubuntu 24.04 (any g++ ≥ 8 with C++17 works).

## 2. Build

```bash
cd vmsim
make            # produces ./vmsim
```

| Make target        | What it does                                           |
|--------------------|--------------------------------------------------------|
| `make`             | build `./vmsim`                                        |
| `make test`        | build and run unit tests + command-line tests          |
| `make run`         | start the interactive menu                             |
| `make experiments` | run all experiments, CSVs into `results/`              |
| `make plots`       | experiments + PNG graphs into `results/`               |
| `make debug`       | rebuild with `-g` and Address/UB sanitizers            |
| `make memcheck`    | run the unit tests under Valgrind                      |
| `make clean`       | delete build output                                    |

## 3. Run

### Interactive menu

```bash
./vmsim
```

```
   1. Simulate one algorithm (step-by-step)
   2. Simulate one algorithm (textbook grid)
   3. Compare all algorithms
   4. Belady's anomaly demo
   5. Address translation (page table + TLB)
   6. TLB size study
   7. Run all experiments (CSV for graphs)
   0. Exit
```

### Command line

```bash
./vmsim help                                            # all commands and options

# one algorithm, step-by-step trace
./vmsim run -a LRU -f 3 -r "7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1"

# textbook-style grid
./vmsim run -a FIFO -f 3 -i tests/data/belady.txt --grid

# compare all algorithms for 1..8 frames, save CSV
./vmsim compare -i tests/data/textbook.txt --fmax 8 -o results/textbook.csv

# generated workload: uniform | locality | loop
./vmsim compare -g locality -n 1000 -p 20 -s 42 --fmax 20

# Belady's anomaly
./vmsim belady

# MMU: address translation with page table + TLB
./vmsim mmu -i tests/data/addresses.txt --page-size 256 --pages 64 -f 4 --tlb 2 -a FIFO

# TLB size vs hit rate
./vmsim tlb

# save a generated reference string to a file
./vmsim gen -g locality -n 200 -p 12 -s 5 -o my_refs.txt
```

**Algorithms:** `FIFO`, `LRU`, `OPT` (or `OPTIMAL`), `CLOCK`, `LFU`.

**Input file formats**

* Reference string: page numbers separated by spaces, commas or new lines.
  `#` starts a comment. Example: `tests/data/textbook.txt`.
* Address trace (MMU): one operation per line, `R` or `W` then the address in
  decimal or `0x` hex. Example: `tests/data/addresses.txt`.

## 4. Test

```bash
make test
```

* `tests/test_main.cpp` – 15 unit-test groups (58,000+ checks): textbook
  answers (FIFO 15 / LRU 12 / OPT 9 faults), Belady's anomaly, hand-traced
  CLOCK and LFU results, and properties checked on 300 random strings
  (OPT is never beaten, LRU/OPT never show Belady's anomaly, hits + faults =
  references, ...), the parser and the MMU.
* `tests/cli_tests.sh` – 13 end-to-end tests of the `vmsim` program,
  including error handling for bad input.

## 5. Reproduce the report's results and graphs

```bash
make plots        # results/*.csv, results/*.png, results/experiments_output.txt
```

All experiments use seed 42, so the numbers are reproducible.

## 6. Project layout

```
vmsim/
├── include/            header files
│   ├── PageReplacer.hpp   abstract policy + FIFO/LRU/OPT/CLOCK/LFU classes
│   ├── Simulator.hpp      run a reference string, statistics, traces
│   ├── RefGen.hpp         generate / parse / load reference strings
│   ├── MMU.hpp            page table, TLB, address translation
│   └── Experiments.hpp    comparisons, Belady, TLB study, experiment suite
├── src/                implementation (.cpp) + main.cpp (CLI and menu)
├── tests/              unit tests, CLI tests, sample input data
├── scripts/            plot_results.py (graphs only)
├── results/            CSV output, graphs, experiment log
├── docs/               proposal, design document, report, slides, diagrams
└── Makefile
```

## 7. Get the code

Repository: https://github.com/Abubakar-dev00/vmsim

```bash
git clone https://github.com/Abubakar-dev00/vmsim.git
cd vmsim
make test && ./vmsim
```

The project documents (proposal, design document, report, slides) are in `docs/`.

## 8. Acknowledgement

As required by the lab guidelines (section 9), the team acknowledges that an
AI assistant (Claude, by Anthropic) was used to help write this project.
References: Silberschatz, Galvin & Gagne, *Operating System Concepts*;
Arpaci-Dusseau, *Operating Systems: Three Easy Pieces*.
