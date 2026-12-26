CXX ?= g++
CXXFLAGS = -std=c++14 -Wall -Wextra -Iinclude
LIB = src/Lexer.cpp src/Parser.cpp src/Netlist.cpp src/Optimizer.cpp

all: minivc

minivc: $(LIB) src/main.cpp include/*.h
	$(CXX) $(CXXFLAGS) $(LIB) src/main.cpp -o minivc

test: $(LIB) tests/tests.cpp include/*.h
	$(CXX) $(CXXFLAGS) $(LIB) tests/tests.cpp -o run_tests
	./run_tests

clean:
	rm -f minivc run_tests *.net

.PHONY: all test clean
