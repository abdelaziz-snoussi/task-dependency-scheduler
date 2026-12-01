#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

#include "critical_path.hpp"
#include "task_graph.hpp"

TEST(CriticalPath, EmptyGraph) {
    TaskGraph g;
    auto r = computeCriticalPath(g);
    EXPECT_EQ(r.projectDuration, 0);
    EXPECT_TRUE(r.criticalPath.empty());
}

TEST(CriticalPath, Chain) {
    TaskGraph g;
    int a = g.addTask("a", 1);
    int b = g.addTask("b", 2);
    int c = g.addTask("c", 3);
    g.addDependency(a, b);
    g.addDependency(b, c);

    auto r = computeCriticalPath(g);
    EXPECT_EQ(r.projectDuration, 6);
    EXPECT_EQ(r.criticalPath, (std::vector<int>{a, b, c}));
    EXPECT_EQ(r.earliestStart[c], 3);
    EXPECT_EQ(r.slack[a], 0);
    EXPECT_EQ(r.slack[b], 0);
    EXPECT_EQ(r.slack[c], 0);
}

TEST(CriticalPath, DiamondWithSlack) {
    TaskGraph g;
    int a = g.addTask("a", 2);
    int b = g.addTask("b", 3);
    int c = g.addTask("c", 1);
    int d = g.addTask("d", 2);
    g.addDependency(a, b);
    g.addDependency(a, c);
    g.addDependency(b, d);
    g.addDependency(c, d);

    auto r = computeCriticalPath(g);
    EXPECT_EQ(r.projectDuration, 7);
    EXPECT_EQ(r.criticalPath, (std::vector<int>{a, b, d}));
    EXPECT_EQ(r.slack[c], 2);
    EXPECT_EQ(r.earliestStart[c], 2);
    EXPECT_EQ(r.latestStart[c], 4);
}

TEST(CriticalPath, IndependentTasks) {
    TaskGraph g;
    int a = g.addTask("a", 4);
    int b = g.addTask("b", 2);

    auto r = computeCriticalPath(g);
    EXPECT_EQ(r.projectDuration, 4);
    EXPECT_EQ(r.criticalPath, (std::vector<int>{a}));
    EXPECT_EQ(r.slack[b], 2);
}

TEST(CriticalPath, CycleThrows) {
    TaskGraph g;
    int a = g.addTask("a", 1);
    int b = g.addTask("b", 1);
    g.addDependency(a, b);
    g.addDependency(b, a);
    EXPECT_THROW(computeCriticalPath(g), std::invalid_argument);
}