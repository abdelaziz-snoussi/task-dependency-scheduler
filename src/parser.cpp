#include "parser.hpp"

#include <istream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

[[noreturn]] void fail(int lineNo, const std::string& message) {
    throw std::runtime_error("line " + std::to_string(lineNo) + ": " + message);
}

}  // namespace

TaskGraph parseTaskGraph(std::istream& in) {
    TaskGraph graph;
    std::map<std::string, int> ids;

    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;

        auto hash = line.find('#');
        if (hash != std::string::npos) {
            line.erase(hash);
        }

        std::istringstream ss(line);
        std::string keyword;
        if (!(ss >> keyword)) {
            continue;  // blank or comment-only line
        }

        if (keyword == "task") {
            std::string name;
            int duration = 0;
            std::string extra;
            if (!(ss >> name >> duration) || (ss >> extra)) {
                fail(lineNo, "expected: task <name> <duration>");
            }
            if (ids.count(name) != 0) {
                fail(lineNo, "duplicate task name '" + name + "'");
            }
            try {
                ids[name] = graph.addTask(name, duration);
            } catch (const std::invalid_argument& e) {
                fail(lineNo, e.what());
            }
        } else if (keyword == "dep") {
            std::string before, after, extra;
            if (!(ss >> before >> after) || (ss >> extra)) {
                fail(lineNo, "expected: dep <before_name> <after_name>");
            }
            auto b = ids.find(before);
            auto a = ids.find(after);
            if (b == ids.end()) {
                fail(lineNo, "unknown task '" + before + "'");
            }
            if (a == ids.end()) {
                fail(lineNo, "unknown task '" + after + "'");
            }
            try {
                graph.addDependency(b->second, a->second);
            } catch (const std::invalid_argument& e) {
                fail(lineNo, e.what());
            }
        } else {
            fail(lineNo, "unknown keyword '" + keyword + "'");
        }
    }
    return graph;
}