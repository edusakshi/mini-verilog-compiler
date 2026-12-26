#include "Netlist.h"
#include <map>
#include <set>
#include <stdexcept>

namespace {

void fail(int line, const std::string& message) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + message);
}

class Elaborator {
public:
    explicit Elaborator(const Module& m) : module_(m) {}

    Netlist run() {
        result_.moduleName = module_.name;
        declare();
        for (const Assign& a : module_.assigns) {
            drive(a.target, a.line);
            lower(*a.value, a.target);
        }
        for (const GateInstance& g : module_.gates) {
            for (const std::string& in : g.inputs) use(in, g.line);
            drive(g.output, g.line);
            add({g.type, g.output, g.inputs}, g.line);
        }
        checkDriven();
        sortGates();
        return result_;
    }

private:
    void declare() {
        for (const Declaration& d : module_.declarations) {
            if (!kind_.emplace(d.name, d.kind).second)
                fail(d.line, "'" + d.name + "' is declared twice");
            if (d.kind == "input") result_.inputs.push_back(d.name);
            if (d.kind == "output") result_.outputs.push_back(d.name);
        }
        for (const std::string& port : module_.ports) {
            const auto it = kind_.find(port);
            if (it == kind_.end() || it->second == "wire")
                throw std::runtime_error("port '" + port + "' needs input or output");
        }
    }

    void use(const std::string& name, int line) {
        if (!kind_.count(name)) fail(line, "'" + name + "' is not declared");
        used_.emplace(name, line);
    }

    void drive(const std::string& name, int line) {
        if (!kind_.count(name)) fail(line, "'" + name + "' is not declared");
        if (kind_[name] == "input") fail(line, "cannot assign to input '" + name + "'");
        if (!driven_.insert(name).second)
            fail(line, "'" + name + "' has more than one driver");
    }

    void add(const Gate& gate, int line) {
        lineOf_[gate.output] = line;
        result_.gates.push_back(gate);
    }

    // Returns a new wire name that the user has not declared.
    std::string newWire() {
        std::string name;
        do {
            name = "_n" + std::to_string(++counter_);
        } while (kind_.count(name));
        return name;
    }

    // Returns the signal holding the value of an expression.
    std::string value(const Expr& e) {
        if (e.op == "id") {
            use(e.name, e.line);
            return e.name;
        }
        const std::string wire = newWire();
        lower(e, wire);
        return wire;
    }

    // Emits gates so that 'target' receives the value of the expression.
    void lower(const Expr& e, const std::string& target) {
        if (e.op == "id") {
            add({"BUF", target, {value(e)}}, e.line);
            return;
        }
        Gate gate{e.op, target, {}};
        for (const auto& arg : e.args) gate.inputs.push_back(value(*arg));
        add(gate, e.line);
    }

    void checkDriven() {
        for (const auto& u : used_)
            if (kind_[u.first] != "input" && !driven_.count(u.first))
                fail(u.second, "'" + u.first + "' is used but never driven");
        for (const std::string& out : result_.outputs)
            if (!driven_.count(out))
                throw std::runtime_error("output '" + out + "' is never driven");
    }

    // Depth first topological sort; also detects combinational loops.
    void sortGates() {
        std::map<std::string, size_t> driver;
        for (size_t i = 0; i < result_.gates.size(); ++i)
            driver[result_.gates[i].output] = i;

        std::vector<Gate> sorted;
        std::vector<int> state(result_.gates.size(), 0);  // 0 new, 1 visiting, 2 done
        for (size_t i = 0; i < result_.gates.size(); ++i) visit(i, driver, state, sorted);
        result_.gates = sorted;
    }

    void visit(size_t i, const std::map<std::string, size_t>& driver,
               std::vector<int>& state, std::vector<Gate>& sorted) {
        const Gate& gate = result_.gates[i];
        if (state[i] == 2) return;
        if (state[i] == 1)
            fail(lineOf_[gate.output], "combinational loop through '" + gate.output + "'");
        state[i] = 1;
        for (const std::string& in : gate.inputs) {
            const auto it = driver.find(in);
            if (it != driver.end()) visit(it->second, driver, state, sorted);
        }
        state[i] = 2;
        sorted.push_back(gate);
    }

    const Module& module_;
    Netlist result_;
    std::map<std::string, std::string> kind_;
    std::map<std::string, int> used_, lineOf_;
    std::set<std::string> driven_;
    int counter_ = 0;
};

}  // namespace

Netlist elaborate(const Module& module) {
    return Elaborator(module).run();
}

void writeNetlist(std::ostream& out, const Netlist& n) {
    out << "# module " << n.moduleName << "\ninput";
    for (const std::string& s : n.inputs) out << ' ' << s;
    out << "\noutput";
    for (const std::string& s : n.outputs) out << ' ' << s;
    out << "\n\n";
    for (const Gate& g : n.gates) {
        out << "gate " << g.type << ' ' << g.output;
        for (const std::string& in : g.inputs) out << ' ' << in;
        out << '\n';
    }
}
