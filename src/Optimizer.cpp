#include <algorithm>
#include <map>
#include <set>
#include "Netlist.h"

namespace {

// Pass 1: walk gates in topological order and reuse existing signals.
//  - buffers:            BUF(a)        -> a
//  - double negation:    NOT(NOT(a))   -> a
//  - idempotence:        AND(a, a)     -> a
//  - common subexpression: two gates with same type and inputs share one
Netlist simplify(const Netlist& n) {
    const std::set<std::string> outputs(n.outputs.begin(), n.outputs.end());
    std::map<std::string, std::string> alias;  // removed signal -> replacement
    std::map<std::string, std::string> negated;  // output of a NOT -> its input
    std::map<std::string, std::string> seen;   // gate signature -> output

    Netlist result = n;
    result.gates.clear();

    for (Gate g : n.gates) {
        for (std::string& in : g.inputs)
            if (alias.count(in)) in = alias[in];

        const bool andLike = g.type == "AND" || g.type == "NAND";
        const bool orLike = g.type == "OR" || g.type == "NOR";
        if (andLike || orLike) {  // drop repeated inputs
            std::vector<std::string> unique;
            for (const std::string& in : g.inputs)
                if (std::find(unique.begin(), unique.end(), in) == unique.end())
                    unique.push_back(in);
            g.inputs = unique;
            if (unique.size() == 1)
                g.type = (g.type == "AND" || g.type == "OR") ? "BUF" : "NOT";
        }

        std::string same;  // an existing signal with the same value, if any
        std::string key = g.type;
        if (g.type == "BUF") {
            same = g.inputs[0];
        } else if (g.type == "NOT" && negated.count(g.inputs[0])) {
            same = negated[g.inputs[0]];
        } else {
            std::vector<std::string> sorted = g.inputs;  // inputs commute
            std::sort(sorted.begin(), sorted.end());
            for (const std::string& in : sorted) key += " " + in;
            if (seen.count(key)) same = seen[key];
        }

        if (same.empty()) {
            seen[key] = g.output;
            if (g.type == "NOT") negated[g.output] = g.inputs[0];
            result.gates.push_back(g);
        } else if (outputs.count(g.output)) {
            result.gates.push_back({"BUF", g.output, {same}});  // ports must remain
        } else {
            alias[g.output] = same;
        }
    }
    return result;
}

// Pass 2: keep only gates that some output depends on.
Netlist removeDeadGates(const Netlist& n) {
    std::set<std::string> needed(n.outputs.begin(), n.outputs.end());
    std::vector<Gate> kept;
    for (auto it = n.gates.rbegin(); it != n.gates.rend(); ++it) {
        if (!needed.count(it->output)) continue;
        needed.insert(it->inputs.begin(), it->inputs.end());
        kept.push_back(*it);
    }
    std::reverse(kept.begin(), kept.end());

    Netlist result = n;
    result.gates = kept;
    return result;
}

}  // namespace

Netlist optimize(const Netlist& netlist) {
    return removeDeadGates(simplify(netlist));
}
