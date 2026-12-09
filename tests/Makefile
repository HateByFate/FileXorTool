# Тесты ядра не требуют Qt: только компилятор C++17.
CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Werror

BIN := build/xorcodec_test
SRCS := xorcodec_test.cpp ../xorcodec.cpp
HEADERS := ../xorcodec.h

.PHONY: all test clean

all: test

$(BIN): $(SRCS) $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -I.. $(SRCS) -o $@

test: $(BIN)
	./$(BIN)

clean:
	rm -rf build
