#include <gtest/gtest.h>

#include <random>
#include <algorithm>
#include <string>
#include <vector>

#include "critical_path.hpp"
#include "list_scheduler.hpp"
#include "priority_policy.hpp"
#include "task_graph.hpp"

namespace {

// Builds a random DAG: edges only go from a lower index to a higher index.
TaskGraph randomDag(std::mt19937& rng, int n) {
    TaskGraph g;
    std::uniform_int_distribution<int> dur(1, 9);
    for (int i = 0; i < n; ++i) {
        g.addTask("t" + std::to_string(i), dur(rng));
    }
    std::uniform_int_distribution<int> coin(0, 99);
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (coin(rng) < 15) {
                g.addDependency(i, j);
            }
        }
    }
    return g;
}

}  // namespace

TEST(RandomGraphs, EverySchedulerProducesValidSchedules) {
    std::mt19937 rng(12345);
    for (int round = 0; round < 200; ++round) {
        int n = 1 + static_cast<int>(rng() % 25);
        int cores = 1 + static_cast<int>(rng() % 4);
        TaskGraph g = randomDag(rng, n);
        auto cp = computeCriticalPath(g);

        int totalWork = 0;
        for (int i = 0; i < n; ++i) {
            totalWork += g.task(i).duration;
        }

        for (const std::string name : {"fifo", "lpt", "critical"}) {
            auto policy = makePolicy(name, g, cp);
            auto r = scheduleOnCores(g, cores, *policy);

            ASSERT_EQ(r.tasks.size(), g.size());
            // Lower bound: cannot beat the critical path or the work / cores.
            EXPECT_GE(r.makespan, cp.projectDuration);
            EXPECT_GE(r.makespan * cores, totalWork);
            // Upper bound: never worse than running everything serially.
            EXPECT_LE(r.makespan, totalWork);

            std::vector<int> start(n, -1), finish(n, -1);
            for (const auto& t : r.tasks) {
                ASSERT_EQ(start[t.taskId], -1);
                start[t.taskId] = t.start;
                finish[t.taskId] = t.finish;
            }
            for (int u = 0; u < n; ++u) {
                for (int p : g.predecessors(u)) {
                    ASSERT_GE(start[u], finish[p]);
                }
            }
            for (std::size_t i = 0; i < r.tasks.size(); ++i) {
                for (std::size_t j = i + 1; j < r.tasks.size(); ++j) {
                    if (r.tasks[i].core == r.tasks[j].core) {
                        bool overlap = r.tasks[i].start < r.tasks[j].finish &&
                                       r.tasks[j].start < r.tasks[i].finish;
                        ASSERT_FALSE(overlap);
                    }
                }
            }
        }
    }
}

TEST(RandomGraphs, CriticalPathMatchesLongestPath) {
    std::mt19937 rng(777);
    for (int round = 0; round < 200; ++round) {
        int n = 1 + static_cast<int>(rng() % 20);
        TaskGraph g = randomDag(rng, n);
        auto cp = computeCriticalPath(g);

        // Independent check: longest path via DP in index order
        // (valid because every edge goes from a lower to a higher index).
        std::vector<int> longest(n, 0);
        int best = 0;
        for (int u = 0; u < n; ++u) {
            int start = 0;
            for (int p : g.predecessors(u)) {
                start = std::max(start, longest[p]);
            }
            longest[u] = start + g.task(u).duration;
            best = std::max(best, longest[u]);
        }
        EXPECT_EQ(cp.projectDuration, best);

        int sum = 0;
        for (int id : cp.criticalPath) {
            sum += g.task(id).duration;
        }
        EXPECT_EQ(sum, best);
    }
}