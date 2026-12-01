#include "list_scheduler.hpp"

#include <algorithm>
#include <stdexcept>

ScheduleResult scheduleOnCores(const TaskGraph& graph,
                               int cores,
                               const PriorityPolicy& policy) {
    if (cores < 1) {
        throw std::invalid_argument("cores must be at least 1");
    }
    if (!graph.topologicalOrder()) {
        throw std::invalid_argument("graph contains a cycle");
    }

    const int n = static_cast<int>(graph.size());
    std::vector<int> remainingPreds(n);
    for (int i = 0; i < n; ++i) {
        remainingPreds[i] = static_cast<int>(graph.predecessors(i).size());
    }

    std::vector<int> ready;
    for (int i = 0; i < n; ++i) {
        if (remainingPreds[i] == 0) {
            ready.push_back(i);
        }
    }

    // Per core: time when it becomes free, and the task it is running (-1 = idle).
    std::vector<int> coreFree(cores, 0);
    std::vector<int> coreTask(cores, -1);

    ScheduleResult result;
    int time = 0;
    int finished = 0;

    while (finished < n) {
        // 1. Complete every task whose finish time has been reached.
        for (int c = 0; c < cores; ++c) {
            if (coreTask[c] != -1 && coreFree[c] <= time) {
                int done = coreTask[c];
                coreTask[c] = -1;
                ++finished;
                for (int s : graph.successors(done)) {
                    if (--remainingPreds[s] == 0) {
                        ready.push_back(s);
                    }
                }
            }
        }

        // 2. Assign ready tasks to idle cores, best priority first.
        std::sort(ready.begin(), ready.end(), [&](int a, int b) {
            return policy.higherPriority(a, b);
        });
        std::size_t used = 0;
        for (int c = 0; c < cores && used < ready.size(); ++c) {
            if (coreTask[c] == -1) {
                int t = ready[used++];
                coreTask[c] = t;
                coreFree[c] = time + graph.task(t).duration;
                result.tasks.push_back({t, c, time, coreFree[c]});
                result.makespan = std::max(result.makespan, coreFree[c]);
            }
        }
        ready.erase(ready.begin(), ready.begin() + used);

        // 3. Jump to the next moment a running task finishes.
        int next = -1;
        for (int c = 0; c < cores; ++c) {
            if (coreTask[c] != -1 && (next == -1 || coreFree[c] < next)) {
                next = coreFree[c];
            }
        }
        if (next == -1) {
            break;  // nothing running and nothing left (finished == n)
        }
        time = next;
    }

    std::sort(result.tasks.begin(), result.tasks.end(),
              [](const ScheduledTask& a, const ScheduledTask& b) {
                  if (a.start != b.start) return a.start < b.start;
                  return a.core < b.core;
              });
    return result;
}