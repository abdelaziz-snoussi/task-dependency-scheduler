#include "task_graph.hpp"

#include <algorithm>
#include <functional>
#include <queue>
#include <stdexcept>

int TaskGraph::addTask(const std::string& name, int duration) {
    if (duration <= 0) {
        throw std::invalid_argument("duration must be positive");
    }
    int id = static_cast<int>(tasks_.size());
    tasks_.push_back({id, name, duration});
    succ_.emplace_back();
    pred_.emplace_back();
    return id;
}

void TaskGraph::checkId(int id) const {
    if (id < 0 || id >= static_cast<int>(tasks_.size())) {
        throw std::out_of_range("invalid task id");
    }
}

void TaskGraph::addDependency(int before, int after) {
    checkId(before);
    checkId(after);
    if (before == after) {
        throw std::invalid_argument("a task cannot depend on itself");
    }
    auto& s = succ_[before];
    if (std::find(s.begin(), s.end(), after) != s.end()) {
        return;  // duplicate edge, ignore
    }
    s.push_back(after);
    pred_[after].push_back(before);
}

std::size_t TaskGraph::size() const {
    return tasks_.size();
}

const Task& TaskGraph::task(int id) const {
    checkId(id);
    return tasks_[id];
}

const std::vector<int>& TaskGraph::successors(int id) const {
    checkId(id);
    return succ_[id];
}

const std::vector<int>& TaskGraph::predecessors(int id) const {
    checkId(id);
    return pred_[id];
}

std::optional<std::vector<int>> TaskGraph::topologicalOrder() const {
    const int n = static_cast<int>(tasks_.size());
    std::vector<int> indegree(n);
    for (int i = 0; i < n; ++i) {
        indegree[i] = static_cast<int>(pred_[i].size());
    }

    std::queue<int> ready;
    for (int i = 0; i < n; ++i) {
        if (indegree[i] == 0) {
            ready.push(i);
        }
    }

    std::vector<int> order;
    order.reserve(n);
    while (!ready.empty()) {
        int u = ready.front();
        ready.pop();
        order.push_back(u);
        for (int v : succ_[u]) {
            if (--indegree[v] == 0) {
                ready.push(v);
            }
        }
    }

    if (static_cast<int>(order.size()) != n) {
        return std::nullopt;  // some tasks never became ready: cycle
    }
    return order;
}

std::vector<int> TaskGraph::findCycle() const {
    const int n = static_cast<int>(tasks_.size());
    // 0 = unvisited, 1 = on current DFS path, 2 = fully processed
    std::vector<int> state(n, 0);
    std::vector<int> parent(n, -1);
    std::vector<int> cycle;

    std::function<bool(int)> dfs = [&](int u) -> bool {
        state[u] = 1;
        for (int v : succ_[u]) {
            if (state[v] == 0) {
                parent[v] = u;
                if (dfs(v)) {
                    return true;
                }
            } else if (state[v] == 1) {
                // Back edge u -> v closes a cycle. Rebuild it via parents.
                cycle.push_back(v);
                for (int x = u; x != v; x = parent[x]) {
                    cycle.push_back(x);
                }
                cycle.push_back(v);
                std::reverse(cycle.begin(), cycle.end());
                return true;
            }
        }
        state[u] = 2;
        return false;
    };

    for (int i = 0; i < n; ++i) {
        if (state[i] == 0 && dfs(i)) {
            break;
        }
    }
    return cycle;
}