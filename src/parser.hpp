#pragma once

#include <iosfwd>

#include "task_graph.hpp"

// Reads a task graph from text. Throws std::runtime_error with a message
// starting with "line N:" if the input is invalid.
TaskGraph parseTaskGraph(std::istream& in);