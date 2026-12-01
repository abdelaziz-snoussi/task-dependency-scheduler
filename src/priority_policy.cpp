#include "priority_policy.hpp"

bool FifoPolicy::higherPriority(int a, int b) const {
    return a < b;
}

std::string FifoPolicy::name() const {
    return "fifo";
}

LongestTaskFirstPolicy::LongestTaskFirstPolicy(const TaskGraph& graph)
    : graph_(graph) {}

bool LongestTaskFirstPolicy::higherPriority(int a, int b) const {
    int da = graph_.task(a).duration;
    int db = graph_.task(b).duration;
    if (da != db) {
        return da > db;
    }
    return a < b;
}

std::string LongestTaskFirstPolicy::name() const {
    return "lpt";
}

CriticalPathPolicy::CriticalPathPolicy(const TaskGraph& graph,
                                       const CriticalPathResult& cp)
    : graph_(graph), cp_(cp) {}

bool CriticalPathPolicy::higherPriority(int a, int b) const {
    if (cp_.slack[a] != cp_.slack[b]) {
        return cp_.slack[a] < cp_.slack[b];
    }
    int da = graph_.task(a).duration;
    int db = graph_.task(b).duration;
    if (da != db) {
        return da > db;
    }
    return a < b;
}

std::string CriticalPathPolicy::name() const {
    return "critical";
}

std::unique_ptr<PriorityPolicy> makePolicy(const std::string& name,
                                           const TaskGraph& graph,
                                           const CriticalPathResult& cp) {
    if (name == "fifo") {
        return std::make_unique<FifoPolicy>();
    }
    if (name == "lpt") {
        return std::make_unique<LongestTaskFirstPolicy>(graph);
    }
    if (name == "critical") {
        return std::make_unique<CriticalPathPolicy>(graph, cp);
    }
    return nullptr;
}