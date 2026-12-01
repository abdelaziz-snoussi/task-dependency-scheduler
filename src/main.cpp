#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "critical_path.hpp"
#include "list_scheduler.hpp"
#include "parser.hpp"
#include "priority_policy.hpp"
#include "report.hpp"
#include "version.hpp"

namespace {

void printUsage() {
    std::cout << projectName() << "\n\n"
              << "Usage: scheduler <file> [--cores N] [--policy NAME]\n\n"
              << "  --cores N       number of cores (default 2)\n"
              << "  --policy NAME   fifo, lpt, critical or all (default all)\n"
              << "  --help          show this message\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string path;
    std::string policyArg = "all";
    int cores = 2;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            printUsage();
            return 0;
        } else if (arg == "--cores") {
            if (i + 1 >= argc) {
                std::cerr << "error: --cores needs a value\n";
                return 1;
            }
            try {
                cores = std::stoi(argv[++i]);
            } catch (const std::exception&) {
                std::cerr << "error: invalid value for --cores\n";
                return 1;
            }
        } else if (arg == "--policy") {
            if (i + 1 >= argc) {
                std::cerr << "error: --policy needs a value\n";
                return 1;
            }
            policyArg = argv[++i];
        } else if (arg.rfind("--", 0) == 0) {
            std::cerr << "error: unknown option '" << arg << "'\n";
            return 1;
        } else if (path.empty()) {
            path = arg;
        } else {
            std::cerr << "error: more than one input file given\n";
            return 1;
        }
    }

    if (path.empty()) {
        printUsage();
        return 1;
    }
    if (cores < 1) {
        std::cerr << "error: --cores must be at least 1\n";
        return 1;
    }

    std::ifstream file(path);
    if (!file) {
        std::cerr << "error: cannot open '" << path << "'\n";
        return 1;
    }

    TaskGraph graph;
    try {
        graph = parseTaskGraph(file);
    } catch (const std::runtime_error& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }

    if (!graph.topologicalOrder()) {
        std::cerr << "error: dependency cycle detected: "
                  << formatCycle(graph, graph.findCycle()) << "\n";
        return 2;
    }

    CriticalPathResult cp = computeCriticalPath(graph);
    printCriticalPath(std::cout, graph, cp);
    std::cout << "\n";

    std::vector<std::string> names;
    if (policyArg == "all") {
        names = {"fifo", "lpt", "critical"};
    } else {
        names = {policyArg};
    }

    for (const std::string& name : names) {
        std::unique_ptr<PriorityPolicy> policy = makePolicy(name, graph, cp);
        if (!policy) {
            std::cerr << "error: unknown policy '" << name
                      << "' (use fifo, lpt, critical or all)\n";
            return 1;
        }
        ScheduleResult result = scheduleOnCores(graph, cores, *policy);
        printSchedule(std::cout, graph, result, policy->name(), cores);
        std::cout << "\n";
    }
    return 0;
}