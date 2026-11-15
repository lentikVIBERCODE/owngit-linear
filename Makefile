CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -g -Isrc
DEPS = build/deps/usr
ifneq ($(wildcard $(DEPS)/include/spdlog),)
CXXFLAGS += -isystem $(DEPS)/include -DFMT_HEADER_ONLY
LDFLAGS += -L$(DEPS)/lib/$(shell $(CXX) -dumpmachine)
else
LOG_LIBS = -lspdlog -lfmt
endif
CORE = build/history.o
all: build/owngit
build/%.o: src/%.cpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@
build/owngit: $(CORE) build/main.o
	$(CXX) $^ $(LDFLAGS) $(LOG_LIBS) -pthread -o $@
-include build/*.d
