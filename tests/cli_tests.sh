#!/usr/bin/env bash
# Command-line tests: run ./vmsim and check the output text.
# Usage: ./tests/cli_tests.sh   (or: make test)
cd "$(dirname "$0")/.." || exit 1
pass=0; fail=0

expect() {   # expect "description" "expected text" command...
    local desc="$1" want="$2"; shift 2
    local out; out="$("$@" 2>&1)"
    if grep -qF -- "$want" <<<"$out"; then
        echo "  [PASS] $desc"; pass=$((pass+1))
    else
        echo "  [FAIL] $desc (expected to find: $want)"; fail=$((fail+1))
    fi
}

echo; echo "  Running command-line tests..."; echo
expect "run FIFO textbook = 15 faults"  "Page faults  : 15" ./vmsim run -a FIFO -f 3 -i tests/data/textbook.txt -q
expect "run LRU textbook = 12 faults"   "Page faults  : 12" ./vmsim run -a LRU  -f 3 -i tests/data/textbook.txt -q
expect "run OPT textbook = 9 faults"    "Page faults  : 9"  ./vmsim run -a OPT  -f 3 -r "7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1" -q
expect "grid view prints total"         "Total page faults = 9" ./vmsim run -a FIFO -f 3 -i tests/data/belady.txt --grid
expect "belady flags the anomaly"       "FIFO faults went UP" ./vmsim belady
expect "compare writes CSV"             "CSV written"       ./vmsim compare -i tests/data/textbook.txt --fmax 5 -o /tmp/vmsim_cmp.csv
expect "mmu detects invalid address"    "INVALID ADDRESS"   ./vmsim mmu -i tests/data/addresses.txt -f 4 --tlb 2
expect "mmu prints EAT"                 "Effective Access Time" ./vmsim mmu -n 20 -q
expect "bad algorithm is rejected"      "unknown algorithm" ./vmsim run -a XYZ
expect "bad page number is rejected"    "invalid page number" ./vmsim run -r "1 2 abc"
expect "zero frames is rejected"        "frames must be > 0" ./vmsim run -f 0 -q
expect "missing file is reported"       "cannot open file"  ./vmsim run -i no_such_file.txt
expect "unknown command"                "Unknown command"   ./vmsim fly

echo; echo "  CLI tests passed: $pass   failed: $fail"
[ "$fail" -eq 0 ]
