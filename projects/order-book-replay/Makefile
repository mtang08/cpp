CXX := clang++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -O0 -g
SOURCES ?= main.cpp

.PHONY: run run-sanitized
run: $(SOURCES) | .build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) -o .build/replay-check
	./.build/replay-check

run-sanitized: $(SOURCES) | .build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer $(SOURCES) -o .build/replay-check-sanitized
	./.build/replay-check-sanitized

.build:
	mkdir -p $@
