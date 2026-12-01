#include "critical_path.hpp"

#include <algorithm>
#include <stdexcept>

CriticalPathResult computeCriticalPath(const TaskGraph& graph) {
    auto orderOpt = graph.topologicalOrder();
    if (!orderOpt) {
        throw std::invalid_argument("graph contains a cycle");
    }
    const std::vector<int>& order = *orderOpt;
    const int n = static_cast<int>(graph.size());

    CriticalPathResult r;
    r.earliestStart.assign(n, 0);
    r.earliestFinish.assign(n, 0);
    r.latestStart.assign(n, 0);
    r.latestFinish.assign(n, 0);
    r.slack.assign(n, 0);

    // Forward pass: earliest times.
    for (int u : order) {
        int es = 0;
        for (int p : graph.predecessors(u)) {
            es = std::max(es, r.earliestFinish[p]);
        }
        r.earliestStart[u] = es;
        r.earliestFinish[u] = es + graph.task(u).duration;
        r.projectDuration = std::max(r.projectDuration, r.earliestFinish[u]);
    }

    // Backward pass: latest times.
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
        int u = *it;
        int lf = r.projectDuration;
        for (int s : graph.successors(u)) {
            lf = std::min(lf, r.latestStart[s]);
        }
        r.latestFinish[u] = lf;
        r.latestStart[u] = lf - graph.task(u).duration;
        r.slack[u] = r.latestStart[u] - r.earliestStart[u];
    }

    // Extract one critical path (smallest ids first, so it is deterministic).
    int current = -1;
    for (int i = 0; i < n; ++i) {
        if (r.slack[i] == 0 && r.earliestStart[i] == 0) {
            current = i;
            break;
        }
    }
    while (current != -1) {
        r.criticalPath.push_back(current);
        int next = -1;
        for (int s : graph.successors(current)) {
            if (r.slack[s] == 0 && r.earliestStart[s] == r.earliestFinish[current]) {
                if (next == -1 || s < next) {
                    next = s;
                }
            }
        }
        current = next;
    }

    return r;
}