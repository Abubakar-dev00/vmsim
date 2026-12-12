# ============================================================================
#  Virtual Memory and Page Replacement Simulator  (OS Lab Project - B1)
#  Team: Abubakar (067), Arham (079), Ghazanfar (056)
#
#  make              build ./vmsim
#  make test         build and run the unit tests
#  make run          start the interactive menu
#  make experiments  run all experiments -> results/*.csv
#  make plots        draw graphs from the CSVs -> results/*.png (needs python3-matplotlib)
#  make debug        build with -g and sanitizers (for GDB / bug hunting)
#  make memcheck     run the tests under Valgrind
#  make clean        remove build files
# ============================================================================
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
CPPFLAGS += -Iinclude

SRC      := src/PageReplacer.cpp src/Simulator.cpp src/RefGen.cpp \
            src/MMU.cpp src/Experiments.cpp
OBJ      := $(SRC:src/%.cpp=build/%.o)
DEPS     := $(OBJ:.o=.d) build/main.d build/test_main.d

.PHONY: all test run experiments plots debug memcheck clean

all: vmsim

vmsim: $(OBJ) build/main.o
	$(CXX) $(CXXFLAGS) $^ -o $@

build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

build/test_main.o: tests/test_main.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

build:
	mkdir -p build

tests/run_tests: $(OBJ) build/test_main.o
	$(CXX) $(CXXFLAGS) $^ -o $@

test: tests/run_tests vmsim
	./tests/run_tests
	bash tests/cli_tests.sh

run: vmsim
	./vmsim

experiments: vmsim
	mkdir -p results
	./vmsim experiments -d results -s 42 | tee results/experiments_output.txt

plots: experiments
	python3 scripts/plot_results.py results

debug: CXXFLAGS = -std=c++17 -Wall -Wextra -g -O0 -fsanitize=address,undefined
debug: clean vmsim

memcheck: tests/run_tests
	valgrind --leak-check=full --error-exitcode=1 ./tests/run_tests

clean:
	rm -rf build vmsim tests/run_tests

-include $(DEPS)
