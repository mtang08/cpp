CXX := clang++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -O0 -g
SANFLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer

.PHONY: run run-sanitized
run:
	$(CXX) $(CXXFLAGS) main.cpp -o exercise
	./exercise

run-sanitized:
	$(CXX) $(CXXFLAGS) $(SANFLAGS) main.cpp -o exercise-sanitized
	./exercise-sanitized
