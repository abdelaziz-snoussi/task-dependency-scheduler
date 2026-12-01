#pragma once

#include <vector>

#include "task_graph.hpp"

// All vectors are indexed by task id.
struct CriticalPathResult {
    std::vector<int> earliestStart;
    std::vector<int> earliestFinish;
    std::vector<int> latestStart;
    std::vector<int> latestFinish;
    std::vector<int> slack;      // latestStart - earliestStart
    int projectDuration = 0;     // minimum total time with unlimited cores
    std::vector<int> criticalPath;  // one longest path, in execution order
};

// Throws std::invalid_argument if the graph contains a cycle.
CriticalPathResult computeCriticalPath(const TaskGraph& graph);