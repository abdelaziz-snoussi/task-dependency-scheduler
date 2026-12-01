#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "parser.hpp"

namespace {

TaskGraph parse(const std::string& text) {
    std::istringstream in(text);
    return parseTaskGraph(in);
}

}  // namespace

TEST(Parser, ValidFile) {
    TaskGraph g = parse("task a 2\ntask b 3\ndep a b\n");
    ASSERT_EQ(g.size(), 2u);
    EXPECT_EQ(g.task(0).name, "a");
    EXPECT_EQ(g.task(1).duration, 3);
    EXPECT_EQ(g.successors(0), (std::vector<int>{1}));
}

TEST(Parser, IgnoresCommentsAndBlankLines) {
    TaskGraph g = parse("# header\n\ntask a 2   # trailing comment\n\n");
    EXPECT_EQ(g.size(), 1u);
}

TEST(Parser, DuplicateTaskNameFails) {
    EXPECT_THROW(parse("task a 1\ntask a 2\n"), std::runtime_error);
}

TEST(Parser, UnknownTaskInDependencyFails) {
    EXPECT_THROW(parse("task a 1\ndep a b\n"), std::runtime_error);
}

TEST(Parser, UnknownKeywordFails) {
    EXPECT_THROW(parse("job a 1\n"), std::runtime_error);
}

TEST(Parser, SelfDependencyFails) {
    EXPECT_THROW(parse("task a 1\ndep a a\n"), std::runtime_error);
}

TEST(Parser, BadDurationFails) {
    EXPECT_THROW(parse("task a abc\n"), std::runtime_error);
    EXPECT_THROW(parse("task a 0\n"), std::runtime_error);
    EXPECT_THROW(parse("task a -2\n"), std::runtime_error);
}

TEST(Parser, MissingFieldsFail) {
    EXPECT_THROW(parse("task a\n"), std::runtime_error);
    EXPECT_THROW(parse("task a 1\ndep a\n"), std::runtime_error);
}

TEST(Parser, ErrorMentionsLineNumber) {
    try {
        parse("task a 1\n\nbogus line\n");
        FAIL() << "expected an exception";
    } catch (const std::runtime_error& e) {
        EXPECT_NE(std::string(e.what()).find("line 3"), std::string::npos);
    }
}