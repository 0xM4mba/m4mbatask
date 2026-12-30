# M4mbaTask -- plain GNU make, no cmake/qmake. Qt moc is invoked by
# explicit rules below.
# Targets: make        build ./M4mbaTask (Qt 5.15 Widgets GUI)
#          make test   build + run unit tests (core only, no Qt)
#          make clean

CXX      ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -O2
CPPFLAGS += -Isrc -Itests -MMD -MP

# Qt 5 (Widgets + Network) -- system packages only, headers need -fPIC on Debian/Fedora.
QT_CFLAGS := $(shell pkg-config --cflags Qt5Widgets Qt5Network) -fPIC -I.
QT_LIBS   := $(shell pkg-config --libs Qt5Widgets Qt5Network)
MOC       := $(shell pkg-config --variable=host_bins Qt5Core)/moc

BIN     := M4mbaTask
TESTBIN := run-tests

CORE_SRCS := $(wildcard src/core/*.cpp)
CORE_OBJS := $(CORE_SRCS:.cpp=.o)
MAIN_OBJ  := src/main.o

GUI_SRCS     := $(filter-out src/gui/moc_%,$(wildcard src/gui/*.cpp))
GUI_MOC_HDRS := src/gui/sampler.h src/gui/graph_widget.h src/gui/cpu_page.h \
                src/gui/gpu_page.h src/gui/memory_page.h \
                src/gui/processes_page.h src/gui/disk_page.h \
                src/gui/net_page.h src/gui/thermals_page.h \
                src/gui/system_page.h src/gui/summary_page.h \
                src/gui/main_window.h
GUI_MOC_SRCS := $(patsubst src/gui/%.h,src/gui/moc_%.cpp,$(GUI_MOC_HDRS))
GUI_OBJS     := $(GUI_SRCS:.cpp=.o) $(GUI_MOC_SRCS:.cpp=.o)

TEST_SRCS := $(wildcard tests/*.cpp)
TEST_OBJS := $(TEST_SRCS:.cpp=.o)

ALL_OBJS := $(CORE_OBJS) $(MAIN_OBJ) $(GUI_OBJS) $(TEST_OBJS)

all: $(BIN)

# -ldl: core/gpu.cpp dlopens libnvidia-ml at runtime (folded into libc
# since glibc 2.34, but the explicit flag keeps older toolchains working)
$(BIN): $(MAIN_OBJ) $(CORE_OBJS) $(GUI_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(QT_LIBS) -ldl

$(TESTBIN): $(TEST_OBJS) $(CORE_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ -ldl

# gui translation units (and generated moc files) need the Qt flags
src/gui/%.o: src/gui/%.cpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(QT_CFLAGS) -c -o $@ $<

src/gui/moc_%.cpp: src/gui/%.h
	$(MOC) $< -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c -o $@ $<

test: $(TESTBIN)
	./$(TESTBIN)

clean:
	rm -f $(BIN) $(TESTBIN) $(ALL_OBJS) $(ALL_OBJS:.o=.d) $(GUI_MOC_SRCS)

-include $(ALL_OBJS:.o=.d)

.PHONY: all test clean
