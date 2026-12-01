#include "report.hpp"

#include <iomanip>
#include <ostream>

std::string formatCycle(const TaskGraph& graph, const std::vector<int>& cycle) {
    std::string s;
    for (std::size_t i = 0; i < cycle.size(); ++i) {
        if (i != 0) {
            s += " -> ";
        }
        s += graph.task(cycle[i]).name;
    }
    return s;
}

void printCriticalPath(std::ostream& out,
                       const TaskGraph& graph,
                       const CriticalPathResult& cp) {
    out << "Minimum project duration (unlimited cores): "
        << cp.projectDuration << "\n";
    out << "Critical path: ";
    for (std::size_t i = 0; i < cp.criticalPath.size(); ++i) {
        if (i != 0) {
            out << " -> ";
        }
        out << graph.task(cp.criticalPath[i]).name;
    }
    out << "\n\n";

    out << std::left << std::setw(16) << "Task" << std::right
        << std::setw(6) << "Dur" << std::setw(6) << "ES" << std::setw(6) << "EF"
        << std::setw(6) << "LS" << std::setw(6) << "LF" << std::setw(7)
        << "Slack" << "\n";
    for (int i = 0; i < static_cast<int>(graph.size()); ++i) {
        out << std::left << std::setw(16) << graph.task(i).name << std::right
            << std::setw(6) << graph.task(i).duration
            << std::setw(6) << cp.earliestStart[i]
            << std::setw(6) << cp.earliestFinish[i]
            << std::setw(6) << cp.latestStart[i]
            << std::setw(6) << cp.latestFinish[i]
            << std::setw(7) << cp.slack[i] << "\n";
    }
}

void printSchedule(std::ostream& out,
                   const TaskGraph& graph,
                   const ScheduleResult& result,
                   const std::string& policyName,
                   int cores) {
    out << "Policy: " << policyName << " | cores: " << cores
        << " | makespan: " << result.makespan << "\n";
    for (int c = 0; c < cores; ++c) {
        out << "  Core " << c << ":";
        for (const auto& t : result.tasks) {
            if (t.core == c) {
                out << " " << graph.task(t.taskId).name << "[" << t.start
                    << "-" << t.finish << "]";
            }
        }
        out << "\n";
    }
}