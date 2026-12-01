#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

#include "critical_path.hpp"
#include "list_scheduler.hpp"
#include "priority_policy.hpp"
#include "task_graph.hpp"

namespace {

// Checks that no dependency is violated, no core runs two tasks at once,
// and every task appears exactly once.
void expectValidSchedule(const TaskGraph& g, const ScheduleResult& r, int cores) {
    ASSERT_EQ(r.tasks.size(), g.size());
    std::vector<int> start(g.size(), -1), finish(g.size(), -1);
    for (const auto& t : r.tasks) {
        ASSERT_EQ(start[t.taskId], -1) << "task scheduled twice";
        ASSERT_GE(t.core, 0);
        ASSERT_LT(t.core, cores);
        EXPECT_EQ(t.finish - t.start, g.task(t.taskId).duration);
        start[t.taskId] = t.start;
        finish[t.taskId] = t.finish;
    }
    for (int u = 0; u < static_cast<int>(g.size()); ++u) {
        for (int p : g.predecessors(u)) {
            EXPECT_GE(start[u], finish[p]);
        }
    }
    for (std::size_t i = 0; i < r.tasks.size(); ++i) {
        for (std::size_t j = i + 1; j < r.tasks.size(); ++j) {
            if (r.tasks[i].core == r.tasks[j].core) {
                bool overlap = r.tasks[i].start < r.tasks[j].finish &&
                               r.tasks[j].start < r.tasks[i].finish;
                EXPECT_FALSE(overlap);
            }
        }
    }
}

}  // namespace

TEST(Scheduler, SingleCoreMakespanIsSumOfDurations) {
    TaskGraph g;
    int a = g.addTask("a", 2);
    int b = g.addTask("b", 3);
    int c = g.addTask("c", 4);
    g.addDependency(a, c);
    (void)b;

    auto cp = computeCriticalPath(g);
    FifoPolicy fifo;
    auto r = scheduleOnCores(g, 1, fifo);
    EXPECT_EQ(r.makespan, 9);
    expectValidSchedule(g, r, 1);
}

TEST(Scheduler, ManyCoresReachCriticalPathLength) {
    TaskGraph g;
    int a = g.addTask("a", 2);
    int b = g.addTask("b", 3);
    int c = g.addTask("c", 1);
    int d = g.addTask("d", 2);
    g.addDependency(a, b);
    g.addDependency(a, c);
    g.addDependency(b, d);
    g.addDependency(c, d);

    auto cp = computeCriticalPath(g);
    FifoPolicy fifo;
    auto r = scheduleOnCores(g, 4, fifo);
    EXPECT_EQ(r.makespan, cp.projectDuration);
    expectValidSchedule(g, r, 4);
}

TEST(Scheduler, PolicyChangesTheOutcome) {
    // 5 independent tasks on 2 cores. FIFO gives makespan 9, LPT gives 8.
    TaskGraph g;
    g.addTask("t0", 2);
    g.addTask("t1", 2);
    g.addTask("t2", 3);
    g.addTask("t3", 3);
    g.addTask("t4", 4);

    auto cp = computeCriticalPath(g);
    FifoPolicy fifo;
    LongestTaskFirstPolicy lpt(g);
    auto rf = scheduleOnCores(g, 2, fifo);
    auto rl = scheduleOnCores(g, 2, lpt);
    expectValidSchedule(g, rf, 2);
    expectValidSchedule(g, rl, 2);
    EXPECT_EQ(rf.makespan, 9);
    EXPECT_EQ(rl.makespan, 8);
}

TEST(Scheduler, CriticalPolicyPrefersTasksWithNoSlack) {
    TaskGraph g;
    int a = g.addTask("a", 1);  // slack 0 (leads to long task)
    int b = g.addTask("b", 5);  // slack 4
    int c = g.addTask("c", 6);  // after a, critical
    g.addDependency(a, c);
    (void)b;

    auto cp = computeCriticalPath(g);
    CriticalPathPolicy policy(g, cp);
    EXPECT_TRUE(policy.higherPriority(a, b));
    EXPECT_FALSE(policy.higherPriority(b, a));

    auto r = scheduleOnCores(g, 1, policy);
    ASSERT_FALSE(r.tasks.empty());
    EXPECT_EQ(r.tasks.front().taskId, a);
    expectValidSchedule(g, r, 1);
}

TEST(Scheduler, InvalidInputsThrow) {
    TaskGraph g;
    int a = g.addTask("a", 1);
    int b = g.addTask("b", 1);
    FifoPolicy fifo;
    EXPECT_THROW(scheduleOnCores(g, 0, fifo), std::invalid_argument);

    g.addDependency(a, b);
    g.addDependency(b, a);
    EXPECT_THROW(scheduleOnCores(g, 2, fifo), std::invalid_argument);
}

TEST(PolicyFactory, KnownAndUnknownNames) {
    TaskGraph g;
    g.addTask("a", 1);
    auto cp = computeCriticalPath(g);
    EXPECT_NE(makePolicy("fifo", g, cp), nullptr);
    EXPECT_NE(makePolicy("lpt", g, cp), nullptr);
    EXPECT_NE(makePolicy("critical", g, cp), nullptr);
    EXPECT_EQ(makePolicy("nope", g, cp), nullptr);
    EXPECT_EQ(makePolicy("lpt", g, cp)->name(), "lpt");
}