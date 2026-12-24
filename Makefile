CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -g -ffile-prefix-map="$(CURDIR)"=. -Isrc
DEPS = build/deps/usr
ifneq ($(wildcard $(DEPS)/include/spdlog),)
CXXFLAGS += -isystem $(DEPS)/include -DFMT_HEADER_ONLY
LDFLAGS += -L$(DEPS)/lib/$(shell $(CXX) -dumpmachine)
else
LOG_LIBS = -lspdlog -lfmt
endif
CORE = $(patsubst src/%.cpp,build/%.o,$(filter-out src/main.cpp,$(wildcard src/*.cpp)))
all: build/owngit
build/%.o: src/%.cpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@
build/owngit: $(CORE) build/main.o
	$(CXX) $^ $(LDFLAGS) $(LOG_LIBS) -pthread -o $@
-include build/*.d
build/tests: tests/tests.cpp $(CORE) src/*.hpp
	$(CXX) $(CXXFLAGS) $< $(CORE) $(LDFLAGS) -lgtest_main -lgtest -pthread -o $@
test: build/tests build/owngit
	./build/tests
	bash tests/cli.sh
	bash tests/extensions.sh
.PHONY: all test

# Совместимость Clang с fmt 9 только при статическом анализе.
.PHONY: tidy
tidy:
	clang-tidy --warnings-as-errors='*' src/*.cpp tests/*.cpp -- $(CXXFLAGS) -DFMT_CONSTEVAL=
