#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

#include "task_graph.hpp"

TEST(TaskGraph, AddTaskReturnsSequentialIds) {
    TaskGraph g;
    EXPECT_EQ(g.addTask("a", 1), 0);
    EXPECT_EQ(g.addTask("b", 2), 1);
    EXPECT_EQ(g.size(), 2u);
    EXPECT_EQ(g.task(1).name, "b");
    EXPECT_EQ(g.task(1).duration, 2);
}

TEST(TaskGraph, RejectsNonPositiveDuration) {
    TaskGraph g;
    EXPECT_THROW(g.addTask("a", 0), std::invalid_argument);
    EXPECT_THROW(g.addTask("a", -3), std::invalid_argument);
}

TEST(TaskGraph, RejectsInvalidDependencies) {
    TaskGraph g;
    int a = g.addTask("a", 1);
    EXPECT_THROW(g.addDependency(a, 5), std::out_of_range);
    EXPECT_THROW(g.addDependency(-1, a), std::out_of_range);
    EXPECT_THROW(g.addDependency(a, a), std::invalid_argument);
}

TEST(TaskGraph, DuplicateDependencyIsIgnored) {
    TaskGraph g;
    int a = g.addTask("a", 1);
    int b = g.addTask("b", 1);
    g.addDependency(a, b);
    g.addDependency(a, b);
    EXPECT_EQ(g.successors(a).size(), 1u);
    EXPECT_EQ(g.predecessors(b).size(), 1u);
}

TEST(TopologicalOrder, EmptyGraph) {
    TaskGraph g;
    auto order = g.topologicalOrder();
    ASSERT_TRUE(order.has_value());
    EXPECT_TRUE(order->empty());
}

TEST(TopologicalOrder, DiamondRespectsDependencies) {
    TaskGraph g;
    int a = g.addTask("a", 1);
    int b = g.addTask("b", 1);
    int c = g.addTask("c", 1);
    int d = g.addTask("d", 1);
    g.addDependency(a, b);
    g.addDependency(a, c);
    g.addDependency(b, d);
    g.addDependency(c, d);

    auto order = g.topologicalOrder();
    ASSERT_TRUE(order.has_value());
    ASSERT_EQ(order->size(), 4u);

    std::vector<int> pos(4);
    for (std::size_t i = 0; i < order->size(); ++i) {
        pos[(*order)[i]] = static_cast<int>(i);
    }
    EXPECT_LT(pos[a], pos[b]);
    EXPECT_LT(pos[a], pos[c]);
    EXPECT_LT(pos[b], pos[d]);
    EXPECT_LT(pos[c], pos[d]);
}

TEST(TopologicalOrder, DisconnectedTasksAreAllIncluded) {
    TaskGraph g;
    g.addTask("a", 1);
    g.addTask("b", 1);
    g.addTask("c", 1);
    auto order = g.topologicalOrder();
    ASSERT_TRUE(order.has_value());
    EXPECT_EQ(order->size(), 3u);
}

TEST(CycleDetection, DetectsThreeNodeCycle) {
    TaskGraph g;
    int a = g.addTask("a", 1);
    int b = g.addTask("b", 1);
    int c = g.addTask("c", 1);
    g.addDependency(a, b);
    g.addDependency(b, c);
    g.addDependency(c, a);

    EXPECT_FALSE(g.topologicalOrder().has_value());

    auto cycle = g.findCycle();
    ASSERT_EQ(cycle.size(), 4u);
    EXPECT_EQ(cycle.front(), cycle.back());
}

TEST(CycleDetection, CycleInsideLargerGraph) {
    TaskGraph g;
    int a = g.addTask("a", 1);
    int b = g.addTask("b", 1);
    int c = g.addTask("c", 1);
    int d = g.addTask("d", 1);
    g.addDependency(a, b);
    g.addDependency(b, c);
    g.addDependency(c, b);  // cycle b <-> c
    g.addDependency(c, d);

    EXPECT_FALSE(g.topologicalOrder().has_value());
    auto cycle = g.findCycle();
    ASSERT_EQ(cycle.size(), 3u);
    EXPECT_EQ(cycle.front(), cycle.back());
}

TEST(CycleDetection, NoCycleReturnsEmpty) {
    TaskGraph g;
    int a = g.addTask("a", 1);
    int b = g.addTask("b", 1);
    g.addDependency(a, b);
    EXPECT_TRUE(g.findCycle().empty());
}