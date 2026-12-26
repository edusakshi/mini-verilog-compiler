#pragma once
#include <ostream>
#include <string>
#include <vector>
#include "Parser.h"

struct Gate {
    std::string type;
    std::string output;
    std::vector<std::string> inputs;
};

// Intermediate representation: a flat list of gates.
struct Netlist {
    std::string moduleName;
    std::vector<std::string> inputs, outputs;
    std::vector<Gate> gates;  // kept in topological order
};

// Checks the meaning of the program and lowers the AST into gates.
// Throws std::runtime_error for undeclared or undriven signals, loops, etc.
Netlist elaborate(const Module& module);

// Removes redundant and unused gates without changing the circuit's logic.
Netlist optimize(const Netlist& netlist);

// Writes the format understood by the Logic Circuit Simulator.
void writeNetlist(std::ostream& out, const Netlist& netlist);
