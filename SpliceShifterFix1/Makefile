# Splice Shifter: no FFT, no armadillo, so not ../Makefile.mk.
CXX ?= g++
CXXFLAGS += -O3 -ffast-math -Wall -fPIC -DPIC -std=gnu++11
LDFLAGS += -shared -lm
ifneq ($(MACOS),true)
LDFLAGS += -Wl,-O1,--as-needed,--no-undefined,--strip-all
endif
ifneq ($(NOOPT),true)
CXXFLAGS += -mtune=generic -msse -msse2 -mfpmath=sse
endif

PLUGIN = mod-spliceshifter-fix1
PLUGIN_SO = $(PLUGIN).so
ifndef INSTALL_PATH
INSTALL_PATH = /usr/local/lib/lv2
endif
INSTALLATION_PATH = $(DESTDIR)$(INSTALL_PATH)/$(PLUGIN).lv2

SRC = src/SpliceShifter.cpp src/SpliceEngine.cpp
OBJ = $(SRC:.cpp=.o)

all: $(PLUGIN_SO)

$(PLUGIN_SO): $(OBJ)
	$(CXX) $^ $(LDFLAGS) -o $@

%.o: %.cpp src/SpliceEngine.h
	$(CXX) $< $(CXXFLAGS) -c -o $@

clean:
	rm -f *.so src/*.o

install: all
	mkdir -p $(INSTALLATION_PATH)
	cp -rL $(PLUGIN_SO) ttl/* $(INSTALLATION_PATH)

.PHONY: all clean install
