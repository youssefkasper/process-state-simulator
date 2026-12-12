# Test Results

## Environment and commands

These results were recorded on 2026-12-13 in a Debian GNU/Linux 12 (bookworm) x86_64 build environment with GCC 12.2.0 and GNU Make 4.3. They are not presented as Arch Linux or Ubuntu results.

The following commands completed successfully:

```sh
make clean
make
make test
make sanitize
```

The strict compilation flags were `-std=c11 -Wall -Wextra -Wpedantic -Werror`. The sanitizer run added AddressSanitizer and UndefinedBehaviorSanitizer with frame pointers enabled.

## Recorded results

| Test layer | Actual result |
| --- | --- |
| Process table | 14 tests, 202 assertions, 0 failures |
| CPU operations | 11 tests, 85 assertions, 0 failures |
| State module | All seven names and all 49 ordered state pairs checked; 0 failures |
| Suspension operations | Accepted mappings, invalid sources, missing PIDs, and preservation checks; 0 failures |
| Real-module integration | 12 tests, 286 assertions, 0 failures |
| Isolated CLI | 31 scenarios, 101 assertions, 0 failures |
| Production CLI | 31 scenarios, 101 assertions, 0 failures |
| Sanitizers | The same complete suite passed with no ASan or UBSan diagnostics |

The state and suspension test programs report failure counts rather than assertion totals, so their checks are not added to the assertion totals of the other suites.

## Required scenarios

| Scenario | Result | Evidence exercised |
| --- | --- | --- |
| T1 Normal path | Passed | Create, active admission, dispatch, termination, and CPU release |
| T2 I/O path | Passed | I/O request, CPU release, and completion to `READY_ACTIVE` |
| T3 Suspend and activate | Passed | Suspended dispatch rejection, activation, and later dispatch |
| T4 Suspended blocked | Passed | I/O, suspension, completion to `READY_SUSPENDED`, and activation |
| T5 CPU rule | Passed | Second dispatch rejected while the first process remains the sole owner |
| T6 Invalid operation | Passed | Dispatch rejected from `NEW` and `TERMINATED` without mutation |

The production CLI scenarios also exercise normal transitions, suspension, activation, both I/O-completion paths, CPU-busy rejection, invalid operations, duplicate PIDs, missing PIDs, empty and populated listings, and input recovery.

## Additional integration coverage

The real-module integration executable also verifies:

- Suspended admission and activation without automatic dispatch
- CPU release after I/O request, running-process suspension, and termination, followed by successful dispatch of another ready process
- Missing-PID rejection for every operation while preserving the table and CPU owner
- Finality of `TERMINATED`
- Every operation from every disallowed source state, with complete table and CPU-owner preservation

## Defects found and corrected

Final integration exposed two command-source checks that focused tests with configurable doubles had not covered:

1. Admission previously checked only the destination. It could therefore reuse a legal transition from a non-`NEW` state. Admission now requires an existing process in `NEW`, and a focused regression test plus the real rejection matrix cover the rule.
2. I/O request previously mapped directly to `BLOCKED_ACTIVE`. This incorrectly allowed `BLOCKED_SUSPENDED -> BLOCKED_ACTIVE` through the I/O-request command. I/O request now requires `RUNNING`, with focused and real-module regression coverage.

Both fixes were followed by successful normal and sanitizer runs of the complete suite.

## Evidence boundary

These are genuine automated build and test results from the environment named above. They are not terminal screenshots and do not replace the assignment's requested demonstration evidence. Use [DEMO_GUIDE.md](DEMO_GUIDE.md) on the team's own machine to capture normal, suspended, CPU-busy, and invalid-operation output. Record the actual distribution and tool versions with those screenshots.
