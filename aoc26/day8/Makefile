CXX      := clang++
CXXFLAGS := -std=c++23 -O2 -Wall -Wextra -Iinclude -MMD -MP

SRC := $(wildcard src/*.cpp)
OBJ := $(SRC:src/%.cpp=build/%.o)
BIN := build/main

.PHONY: all run test clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CXX) $^ -o $@

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build:
	mkdir -p build

run: $(BIN)
	./$(BIN) data/input.txt

test: $(BIN)
	./$(BIN) data/input_test.txt

clean:
	rm -rf build

-include $(OBJ:.o=.d)
