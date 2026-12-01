# Task Dependency Scheduler

A command-line tool written in C++17 that schedules tasks with dependencies. It checks the dependency graph for cycles, computes the critical path, and simulates execution on multiple cores using interchangeable priority policies.

## Features

- **Topological ordering** with cycle detection (Kahn's algorithm). A cycle is reported by task name, for example `a -> b -> c -> a`.
- **Critical path analysis**: earliest/latest start and finish times, slack for every task, and the minimum project duration with unlimited cores.
- **Multi-core list scheduling** on N identical cores.
- **Interchangeable priority policies** behind an abstract interface (Strategy pattern):
  - `fifo`: lowest task id first
  - `lpt`: longest task first
  - `critical`: smallest slack first
- **Plain-text input format** with line-numbered error messages.

## Project structure

```
src/
  task_graph.*       graph, topological sort, cycle detection
  critical_path.*    critical path computation
  priority_policy.*  PriorityPolicy interface and the three policies
  list_scheduler.*   multi-core scheduling simulation
  parser.*           input file parser
  report.*           output formatting
  main.cpp           command-line interface
tests/               Google Test unit, integration and randomized tests
examples/            sample input files and a sample output
```

## Build

Requirements: a C++17 compiler, CMake 3.16 or newer, and Ninja (or any other CMake generator). Google Test is downloaded automatically by CMake.

```
cmake -S . -B build -G Ninja
cmake --build build
```

## Run the tests

```
ctest --test-dir build --output-on-failure
```

The test executable `build/scheduler_tests` can also be run directly to see each test.

## Usage

```
scheduler <file> [--cores N] [--policy fifo|lpt|critical|all]
```

| Option | Meaning | Default |
|---|---|---|
| `--cores N` | number of cores | 2 |
| `--policy NAME` | `fifo`, `lpt`, `critical` or `all` | `all` |
| `--help` | show usage | |

Exit codes: `0` success, `1` invalid arguments or input file, `2` dependency cycle detected.

## Input format

```
# comment
task <name> <duration>
dep <before_name> <after_name>
```

- Names cannot contain spaces. Durations are positive integers.
- A task must be declared before it is used in a `dep` line.
- `dep a b` means `b` cannot start until `a` has finished.

Example (`examples/example.txt`):

```
task design 3
task backend 5
task frontend 4
task tests 2
task deploy 1

dep design backend
dep design frontend
dep backend tests
dep frontend tests
dep tests deploy
```

Run it:

```
build\scheduler.exe examples\example.txt --cores 2 --policy all
```

For this graph the minimum project duration is 11, along the critical path `design -> backend -> tests -> deploy`. The full output is in [`examples/example_output.txt`](examples/example_output.txt).

If the input contains a cycle (see `examples/cycle.txt`), the program prints the cycle and exits with code 2 without scheduling anything.

## Design notes

- All logic lives in a static library (`scheduler_lib`) shared by the command-line program and the tests.
- `PriorityPolicy` is an abstract class with a single method, `higherPriority(a, b)`. The scheduler depends only on this interface, so a new policy is one new class plus one line in the `makePolicy` factory.
- The scheduler is an event-driven simulation: time jumps from one task completion to the next, and every idle core receives the highest-priority ready task.
- Randomized tests build hundreds of random DAGs and check that every schedule respects dependencies, never overlaps tasks on one core, and stays within the theoretical makespan bounds.