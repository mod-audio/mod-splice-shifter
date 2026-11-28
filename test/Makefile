# Offline checks, run on a build machine: `make check` at the top, or
# `make -C test run`. Runs every check in both Search modes. Needs the LV2 headers (LV2_INC).
V ?= SpliceShifter
CXX ?= g++
LV2_INC ?= /usr/include
URI := $(shell sed -n 's/^\#define PLUGIN_URI "\(.*\)"/\1/p' ../$(V)/src/SpliceShifter.cpp)
CXXFLAGS += -O3 -ffast-math -std=gnu++11 -Wall -Wextra -I../$(V)/src -I$(LV2_INC) -DEXPECTED_URI='"$(URI)"'

all: splice_test plugin.so

plugin.so: ../$(V)/src/SpliceShifter.cpp ../$(V)/src/SpliceEngine.cpp ../$(V)/src/SpliceEngine.h
	$(CXX) $(CXXFLAGS) -fPIC -shared ../$(V)/src/SpliceShifter.cpp ../$(V)/src/SpliceEngine.cpp -o $@

splice_test: splice_test.cpp ../$(V)/src/SpliceEngine.cpp ../$(V)/src/SpliceEngine.h
	$(CXX) $(CXXFLAGS) splice_test.cpp ../$(V)/src/SpliceEngine.cpp -ldl -lm -o $@

run: all
	@echo "=== $(V) ($(URI))"
	./splice_test ./plugin.so
	./splice_test --classic ./plugin.so

clean:
	rm -f splice_test plugin.so

.PHONY: all run clean
