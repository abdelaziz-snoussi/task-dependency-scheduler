#pragma once

#include <vector>

#include "priority_policy.hpp"
#include "task_graph.hpp"

struct ScheduledTask {
    int taskId;
    int core;
    int start;
    int finish;
};

struct ScheduleResult {
    std::vector<ScheduledTask> tasks;  // ordered by start time, then core
    int makespan = 0;                  // total time until the last task ends
};

// Simulates running the graph on "cores" identical cores.
// Throws std::invalid_argument if cores < 1 or the graph has a cycle.
ScheduleResult scheduleOnCores(const TaskGraph& graph,
                               int cores,
                               const PriorityPolicy& policy);