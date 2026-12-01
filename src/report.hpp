#pragma once

#include <iosfwd>
#include <string>
#include <vector>

#include "critical_path.hpp"
#include "list_scheduler.hpp"
#include "task_graph.hpp"

// "a -> b -> c -> a"
std::string formatCycle(const TaskGraph& graph, const std::vector<int>& cycle);

void printCriticalPath(std::ostream& out,
                       const TaskGraph& graph,
                       const CriticalPathResult& cp);

void printSchedule(std::ostream& out,
                   const TaskGraph& graph,
                   const ScheduleResult& result,
                   const std::string& policyName,
                   int cores);