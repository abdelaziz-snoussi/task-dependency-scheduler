#pragma once

#include <memory>
#include <string>

#include "critical_path.hpp"
#include "task_graph.hpp"

// Strategy interface: decides which of two ready tasks should run first.
class PriorityPolicy {
public:
    virtual ~PriorityPolicy() = default;

    // Returns true if task "a" should be scheduled before task "b".
    virtual bool higherPriority(int a, int b) const = 0;

    virtual std::string name() const = 0;
};

// Lowest task id first.
class FifoPolicy : public PriorityPolicy {
public:
    bool higherPriority(int a, int b) const override;
    std::string name() const override;
};

// Longest duration first (ties: lowest id).
class LongestTaskFirstPolicy : public PriorityPolicy {
public:
    explicit LongestTaskFirstPolicy(const TaskGraph& graph);
    bool higherPriority(int a, int b) const override;
    std::string name() const override;

private:
    const TaskGraph& graph_;
};

// Smallest slack first (ties: longer duration, then lowest id).
class CriticalPathPolicy : public PriorityPolicy {
public:
    CriticalPathPolicy(const TaskGraph& graph, const CriticalPathResult& cp);
    bool higherPriority(int a, int b) const override;
    std::string name() const override;

private:
    const TaskGraph& graph_;
    const CriticalPathResult& cp_;
};

// Builds a policy from its name: "fifo", "lpt" or "critical".
// Returns nullptr if the name is unknown. The graph and cp must outlive
// the returned policy.
std::unique_ptr<PriorityPolicy> makePolicy(const std::string& name,
                                           const TaskGraph& graph,
                                           const CriticalPathResult& cp);