#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Lexer.h"

// Node of an expression tree. A leaf has op "id" and holds a signal name.
struct Expr {
    std::string op;    // "id", "NOT", "AND", "OR", "XOR", "XNOR"
    std::string name;  // only for "id"
    int line;
    std::vector<std::unique_ptr<Expr>> args;
};

struct Declaration {
    std::string kind;  // "input", "output" or "wire"
    std::string name;
    int line;
};

struct Assign {
    std::string target;
    std::unique_ptr<Expr> value;
    int line;
};

// Built-in gate such as: and g1 (out, a, b);
struct GateInstance {
    std::string type;  // upper case
    std::string output;
    std::vector<std::string> inputs;
    int line;
};

// Abstract syntax tree of one module.
struct Module {
    std::string name;
    std::vector<std::string> ports;
    std::vector<Declaration> declarations;
    std::vector<Assign> assigns;
    std::vector<GateInstance> gates;
};

// Recursive descent parser. Throws std::runtime_error with a line number.
Module parse(const std::vector<Token>& tokens);
