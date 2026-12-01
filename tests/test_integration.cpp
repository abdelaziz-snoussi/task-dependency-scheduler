#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <vector>

#include "critical_path.hpp"
#include "list_scheduler.hpp"
#include "parser.hpp"
#include "priority_policy.hpp"
#include "report.hpp"

namespace {

const char* kExample =
    "task design 3\n"
    "task backend 5\n"
    "task frontend 4\n"
    "task tests 2\n"
    "task deploy 1\n"
    "dep design backend\n"
    "dep design frontend\n"
    "dep backend tests\n"
    "dep frontend tests\n"
    "dep tests deploy\n";

}  // namespace

TEST(Integration, ExampleFileCriticalPath) {
    std::istringstream in(kExample);
    TaskGraph g = parseTaskGraph(in);
    auto cp = computeCriticalPath(g);
    EXPECT_EQ(cp.projectDuration, 11);
    ASSERT_EQ(cp.criticalPath.size(), 4u);
    EXPECT_EQ(g.task(cp.criticalPath[0]).name, "design");
    EXPECT_EQ(g.task(cp.criticalPath[1]).name, "backend");
    EXPECT_EQ(g.task(cp.criticalPath[2]).name, "tests");
    EXPECT_EQ(g.task(cp.criticalPath[3]).name, "deploy");
}

TEST(Integration, ExampleFileSchedules) {
    std::istringstream in(kExample);
    TaskGraph g = parseTaskGraph(in);
    auto cp = computeCriticalPath(g);

    for (const std::string name : {"fifo", "lpt", "critical"}) {
        auto policy = makePolicy(name, g, cp);
        ASSERT_NE(policy, nullptr);
        auto one = scheduleOnCores(g, 1, *policy);
        EXPECT_EQ(one.makespan, 15) << name;
        auto two = scheduleOnCores(g, 2, *policy);
        EXPECT_EQ(two.makespan, 11) << name;
    }
}

TEST(Integration, CycleIsReportedByName) {
    std::istringstream in("task a 1\ntask b 1\ndep a b\ndep b a\n");
    TaskGraph g = parseTaskGraph(in);
    EXPECT_FALSE(g.topologicalOrder().has_value());
    std::string text = formatCycle(g, g.findCycle());
    EXPECT_NE(text.find("a"), std::string::npos);
    EXPECT_NE(text.find("b"), std::string::npos);
    EXPECT_NE(text.find("->"), std::string::npos);
}

TEST(Integration, ReportPrintsCoreLines) {
    std::istringstream in(kExample);
    TaskGraph g = parseTaskGraph(in);
    auto cp = computeCriticalPath(g);
    auto policy = makePolicy("fifo", g, cp);
    auto r = scheduleOnCores(g, 2, *policy);
    std::ostringstream out;
    printSchedule(out, g, r, policy->name(), 2);
    std::string s = out.str();
    EXPECT_NE(s.find("Policy: fifo"), std::string::npos);
    EXPECT_NE(s.find("Core 0:"), std::string::npos);
    EXPECT_NE(s.find("Core 1:"), std::string::npos);
}