#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include "Netlist.h"

int main(int argc, char** argv) {
    std::string inputPath, outputPath;
    bool optimizeOn = true;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--no-opt") optimizeOn = false;
        else if (arg == "-o" && i + 1 < argc) outputPath = argv[++i];
        else if (inputPath.empty() && !arg.empty() && arg[0] != '-') inputPath = arg;
        else {
            std::cerr << "unknown or incomplete option: " << arg << '\n';
            return 1;
        }
    }
    if (inputPath.empty()) {
        std::cerr << "Usage: minivc <file.v> [-o out.net] [--no-opt]\n";
        return 1;
    }

    try {
        std::ifstream file(inputPath.c_str());
        if (!file) throw std::runtime_error("cannot open " + inputPath);
        std::stringstream source;
        source << file.rdbuf();

        Netlist netlist = elaborate(parse(tokenize(source.str())));
        const size_t before = netlist.gates.size();
        if (optimizeOn) netlist = optimize(netlist);

        if (outputPath.empty()) {
            writeNetlist(std::cout, netlist);
        } else {
            std::ofstream out(outputPath.c_str());
            if (!out) throw std::runtime_error("cannot write " + outputPath);
            writeNetlist(out, netlist);
        }
        std::cerr << "gates: " << before << " -> " << netlist.gates.size() << '\n';
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
