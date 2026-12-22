CXX ?= g++
FLAGS = -std=c++17 -Wall -Wextra
SOURCES = $(wildcard src/*.cpp)
HEADERS = $(wildcard src/*.h)
LIBRARY = $(filter-out src/main.cpp,$(SOURCES))

lc: $(SOURCES) $(HEADERS)
	$(CXX) $(FLAGS) -O2 $(SOURCES) -o $@

run_tests: tests/test_planner.cpp $(LIBRARY) $(HEADERS)
	$(CXX) $(FLAGS) -g -O1 -fsanitize=address,undefined $< $(LIBRARY) -o $@

test: run_tests
	./run_tests

clean:
	rm -f lc run_tests

.PHONY: test clean
