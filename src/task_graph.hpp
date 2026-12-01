#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

struct Task {
    int id;
    std::string name;
    int duration;
};

// Directed acyclic graph of tasks. An edge "before -> after" means
// "after" cannot start until "before" has finished.
class TaskGraph {
public:
    // Returns the id of the new task. Ids are 0, 1, 2, ... in insertion order.
    int addTask(const std::string& name, int duration);

    // "before" must finish before "after" can start.
    void addDependency(int before, int after);

    std::size_t size() const;
    const Task& task(int id) const;
    const std::vector<int>& successors(int id) const;
    const std::vector<int>& predecessors(int id) const;

    // Kahn's algorithm. Returns std::nullopt if the graph has a cycle.
    std::optional<std::vector<int>> topologicalOrder() const;

    // Returns one cycle as a list of ids where the first and last id are
    // the same (e.g. 0 1 2 0). Returns an empty vector if there is no cycle.
    std::vector<int> findCycle() const;

private:
    void checkId(int id) const;

    std::vector<Task> tasks_;
    std::vector<std::vector<int>> succ_;
    std::vector<std::vector<int>> pred_;
};