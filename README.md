# Mini Verilog Compiler

Compiles a combinational subset of Verilog into an optimized gate-level
netlist, written in C++14.

## Pipeline
source -> Lexer -> Parser (AST) -> Elaboration (checks + gates) -> Optimizer -> netlist

## Supported
- One module, both port declaration styles
- `input`, `output`, `wire` (single bit)
- `assign` with `~ & ^ ~^ |` and parentheses
- Gate instances: `and or not nand nor xor xnor buf`
- `//` and `/* */` comments

## Optimizations
Buffer removal, double negation, idempotence, common subexpression
elimination and dead gate removal.

## Errors reported
Syntax errors, undeclared or undriven signals, multiple drivers, assignment
to an input, and combinational loops.

## Build and run
Windows:

    build.bat
    minivc.exe examples/redundant.v
    minivc.exe examples/full_adder.v -o full_adder.net

Linux:

    make
    make test
    ./minivc examples/redundant.v

## Using it with the Logic Circuit Simulator
The output is the simulator's netlist format:

    logicsim full_adder.net --truth-table

## Not supported
Sequential logic (`always`), vectors, constants, and multiple modules.
