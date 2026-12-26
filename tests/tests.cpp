#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include "Netlist.h"

static int failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::cerr << "FAILED line " << __LINE__ << ": " #cond "\n"; \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static Netlist compile(const std::string& source) {
    return elaborate(parse(tokenize(source)));
}

static bool rejects(const std::string& source) {
    try {
        compile(source);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

// Evaluates a netlist for one input row and returns the outputs as "0101".
static std::string evaluate(const Netlist& n, unsigned row) {
    std::map<std::string, int> v;
    for (size_t i = 0; i < n.inputs.size(); ++i) v[n.inputs[i]] = (row >> i) & 1;
    for (const Gate& g : n.gates) {
        int ones = 0;
        for (const std::string& in : g.inputs) ones += v.at(in);
        const int count = static_cast<int>(g.inputs.size());
        bool result = false;
        if (g.type == "AND") result = ones == count;
        else if (g.type == "NAND") result = ones != count;
        else if (g.type == "OR" || g.type == "BUF") result = ones > 0;
        else if (g.type == "NOR" || g.type == "NOT") result = ones == 0;
        else if (g.type == "XOR") result = ones % 2 == 1;
        else if (g.type == "XNOR") result = ones % 2 == 0;
        v[g.output] = result;
    }
    std::string out;
    for (const std::string& name : n.outputs) out += v.at(name) ? '1' : '0';
    return out;
}

// Optimization must never change what the circuit computes.
static void checkEquivalent(const std::string& source) {
    const Netlist plain = compile(source);
    const Netlist small = optimize(plain);
    for (unsigned row = 0; row < (1u << plain.inputs.size()); ++row)
        CHECK(evaluate(plain, row) == evaluate(small, row));
}

static const std::string kHeader = "module t(input a, input b, input c, output y);\n";

static std::string body(const std::string& statements) {
    return kHeader + statements + "\nendmodule\n";
}

int main() {
    // precedence: & binds tighter than |
    const Netlist p = compile(body("assign y = a | b & c;"));
    CHECK(evaluate(p, 1) == "1");  // a=1
    CHECK(evaluate(p, 2) == "0");  // b=1 only

    // optimizations
    CHECK(optimize(compile(body("assign y = ~~a;"))).gates.size() == 1);
    CHECK(optimize(compile(body("assign y = (a & b) | (b & a);"))).gates.size() == 2);
    CHECK(optimize(compile(body("wire w; assign w = a ^ b; assign y = c;"))).gates.size() == 1);

    checkEquivalent(body("assign y = ~~a & a | (b ^ c) & (c ^ b);"));
    checkEquivalent(body("wire w, x; nand (w, a, a); nor (x, b, b); xnor (y, w, x, c);"));
    checkEquivalent(body("assign y = ~(a ~^ b) | ~(~c) & (a & a);"));

    // errors
    CHECK(rejects(body("assign y = d;")));
    CHECK(rejects(body("assign y = a; assign y = b;")));
    CHECK(rejects(body("assign a = b; assign y = c;")));
    CHECK(rejects(body("wire w; assign y = w;")));
    CHECK(rejects(body("wire w; assign w = y & a; assign y = w | b;")));
    CHECK(rejects(body("assign y = a &;")));
    CHECK(rejects(body("assign y = a")));
    CHECK(rejects(body("")));

    if (failures == 0) std::cout << "All tests passed\n";
    return failures == 0 ? 0 : 1;
}
