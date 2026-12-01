#include <gtest/gtest.h>
#include <string>
#include "version.hpp"

TEST(Smoke, ProjectNameIsCorrect) {
    EXPECT_EQ(std::string(projectName()), "Task Dependency Scheduler");
}