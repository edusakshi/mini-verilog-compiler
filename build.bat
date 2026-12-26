@echo off
set FLAGS=-std=c++14 -Wall -Wextra -Iinclude
set LIB=src/Lexer.cpp src/Parser.cpp src/Netlist.cpp src/Optimizer.cpp

g++ %FLAGS% %LIB% src/main.cpp -o minivc.exe || exit /b 1
g++ %FLAGS% %LIB% tests/tests.cpp -o run_tests.exe || exit /b 1
run_tests.exe
