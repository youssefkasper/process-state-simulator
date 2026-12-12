# Test Plan

T1–T26 are covered by the completed unit, real-module integration, and production CLI suites. Their actual results and test environment are recorded in [TEST_RESULTS.md](TEST_RESULTS.md). T27 remains unattempted because transition history is optional and is not included.

CPU expectations refer to the simulated CPU derived from the process table. Tests that start with a running process explicitly identify that owner; a rejected operation must not change it.

## Required integration scenarios

| ID | Preconditions | Actions | Expected state | Expected CPU condition | Actual result |
| --- | --- | --- | --- | --- | --- |
| T1 Normal path | Empty table; PID 1 absent. | Create 1; admit active; dispatch 1; terminate 1. | `NEW -> READY_ACTIVE -> RUNNING -> TERMINATED`; every operation is accepted. | Idle initially; PID 1 owns the CPU only while `RUNNING`; idle after termination. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T2 I/O path | PID 1 created, admitted active, and dispatched. | Request I/O for 1; complete its I/O event. | `RUNNING -> BLOCKED_ACTIVE -> READY_ACTIVE`. | PID 1 owns the CPU before I/O; the CPU is idle immediately after the request and remains idle after completion. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T3 Suspend and activate | PID 1 is `READY_ACTIVE`. | Suspend 1; attempt dispatch; activate 1; dispatch 1. | `READY_ACTIVE -> READY_SUSPENDED`; suspended dispatch is rejected without change; activation gives `READY_ACTIVE`; final dispatch gives `RUNNING`. | Idle through suspension, rejected dispatch, and activation; PID 1 owns the CPU only after the final dispatch. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T4 Suspended blocked | PID 1 is `RUNNING` and owns the CPU. | Request I/O; suspend; complete I/O; activate. | `BLOCKED_ACTIVE`, then `BLOCKED_SUSPENDED`, then `READY_SUSPENDED`, then `READY_ACTIVE`. | Idle immediately after I/O request and throughout the remaining steps; activation does not dispatch. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T5 CPU rule | PIDs 1 and 2 are both `READY_ACTIVE`; CPU idle. | Dispatch 1; attempt to dispatch 2. | PID 1 becomes and remains `RUNNING`; PID 2's second-dispatch attempt is rejected and it remains `READY_ACTIVE`. | PID 1 remains the sole owner; PID 2 never acquires the CPU. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T6 Invalid operation | Fresh table with PID 1 `NEW`; PID 2 has reached `TERMINATED` through the normal path. | Attempt to dispatch PID 1 and then PID 2. | Both attempts are rejected; PID 1 remains `NEW` and PID 2 remains `TERMINATED`. | Idle before and after both rejected attempts. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |

## Process-table and input cases

| ID | Preconditions | Actions | Expected state | Expected CPU condition | Actual result |
| --- | --- | --- | --- | --- | --- |
| T7 Suspended admission | PID 7 exists in `NEW`; CPU idle. | Admit PID 7 as suspended ready. | PID 7 becomes `READY_SUSPENDED`; active admission is not used. | Remains idle; admission never dispatches. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T8 Duplicate PID | PID 1 exists in `NEW`; table count is one. | Attempt to create PID 1 again. | Rejection is clear; one PID 1 remains in `NEW`; count remains one. | Remains idle. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T9 Nonexistent PID | PID 1 is `RUNNING`; PID 999 is absent. Record the full table. | Using 999, attempt active admission, suspended admission, dispatch, I/O request, I/O completion, suspension, activation, and termination. | Every operation is rejected; PID 999 is not created; PID 1 and the table count are unchanged. | PID 1 remains the CPU owner throughout. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T10 Table capacity | Empty table. | Create 20 distinct PIDs, then attempt a 21st distinct PID. | The first 20 processes remain in `NEW`; the 21st creation is rejected; count stays 20. | Remains idle. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T11 PID search | Table contains several distinct processes, including PID 42; PID 99 is absent. Record their states. | Search for 42 and 99; repeat search after other rejected lookups. | PID 42 resolves to the correct stored process; PID 99 returns no match; no stored state or PID changes. | CPU owner, if any, is unchanged. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T12 Invalid menu choices | CLI running with an empty table. | Enter `-1`, `11`, and `999` at the menu, then exit normally. | Each choice is rejected clearly; the menu can be used again; the table remains empty. | Remains idle. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T13 Non-numeric input | CLI running with an empty table. | Enter `abc` at the menu; start creation and enter `abc` at the PID prompt; recover and exit. | Both inputs are rejected clearly; input recovery works; no process is created. | Remains idle. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T14 Invalid numeric and trailing input | CLI running with an empty table. | At menu and PID prompts, exercise `12abc`, `1.5`, blank input, whitespace-only input, and an integer outside the supported `int` range. | Every input is rejected clearly; no prefix is silently accepted; no process or state changes; the CLI remains usable. | Remains idle. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |

## Rejection and state-preservation cases

Each row below uses fresh processes for each listed source state so that one case cannot affect another.

| ID | Preconditions | Actions | Expected state | Expected CPU condition | Actual result |
| --- | --- | --- | --- | --- | --- |
| T15 Termination outside running | Prepare separate processes in `NEW`, `READY_ACTIVE`, `READY_SUSPENDED`, `BLOCKED_ACTIVE`, `BLOCKED_SUSPENDED`, and `TERMINATED`. | Attempt to terminate each process. | All six attempts are rejected; each process remains in its original non-`RUNNING` state. | Idle before and after each fresh case. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T16 Dispatch from disallowed states | Prepare separate processes in `NEW`, `READY_SUSPENDED`, `RUNNING`, `BLOCKED_ACTIVE`, `BLOCKED_SUSPENDED`, and `TERMINATED`. | Attempt to dispatch each process. | All six attempts are rejected; each process remains in its original state. In particular, a running process is not redispatched. | Idle in each fresh non-running case; in the `RUNNING` case, the original process remains the sole owner. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T17 CPU release after I/O request | PID 1 is `RUNNING`; PID 2 is `READY_ACTIVE`. | Request I/O for 1; query the owner; then dispatch 2. | PID 1 becomes `BLOCKED_ACTIVE`; PID 2 can become `RUNNING` afterward. | Owner is empty immediately after I/O request; PID 2 subsequently acquires the idle CPU. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T18 CPU release after suspension | PID 1 is `RUNNING`; PID 2 is `READY_ACTIVE`. | Suspend 1; query the owner; then dispatch 2. | PID 1 becomes `READY_SUSPENDED`; PID 2 can become `RUNNING` afterward. | Owner is empty immediately after suspension; PID 2 subsequently acquires the idle CPU. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T19 CPU release after termination | PID 1 is `RUNNING`; PID 2 is `READY_ACTIVE`. | Terminate 1; query the owner; then dispatch 2. | PID 1 becomes `TERMINATED`; PID 2 can become `RUNNING` afterward. | Owner is empty immediately after termination; PID 2 subsequently acquires the idle CPU. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T20 Activation does not execute | Prepare one `READY_SUSPENDED` process and, in a fresh case, one `BLOCKED_SUSPENDED` process; CPU idle. | Activate each process and inspect its state immediately without a dispatch command. | The first becomes `READY_ACTIVE`; the second becomes `BLOCKED_ACTIVE`; neither becomes `RUNNING`. | Remains idle after both activations. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T21 Terminated is final | PID 1 is `TERMINATED`; CPU idle. Record the table. | Attempt both admission destinations, dispatch, I/O request, I/O completion, suspension, activation, and termination for PID 1. | Every attempt is rejected; PID 1 remains `TERMINATED`; table contents are unchanged. | Remains idle after every attempt. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T22 Every rejected operation preserves state | For each operation, prepare processes in every source state not allowed for that operation by the twelve-transition table. Include attempts on a running process and record all table fields before each attempt. | Exercise invalid source states for active/suspended admission, dispatch, I/O request, I/O completion, suspension, activation, and termination. Also repeat duplicate, absent-PID, full-table, and CPU-busy rejections. | Every rejection preserves the target process's previous state, all other states, PIDs, and table count; no partial update occurs. | The prior owner remains unchanged. Rejected operations on `RUNNING` do not release the CPU; rejected dispatch never reassigns it. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |

## State-module and output cases

| ID | Preconditions | Actions | Expected state | Expected CPU condition | Actual result |
| --- | --- | --- | --- | --- | --- |
| T23 State-name conversion | All seven `ProcessState` values are available from the shared enum. | Convert every enum value with `state_name`. | Returned names are exactly `NEW`, `READY_ACTIVE`, `READY_SUSPENDED`, `RUNNING`, `BLOCKED_ACTIVE`, `BLOCKED_SUSPENDED`, and `TERMINATED`; no process state changes. | Not applicable to pure conversion. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T24 Exhaustive transition validation | The validator and all seven enum values are available; the twelve approved pairs are taken from the requirements. | Evaluate all 49 ordered source/destination pairs, including self-transitions and every pair from `TERMINATED`. | Exactly the twelve listed pairs are accepted; all other 37 pairs are rejected; validation itself mutates no process. | Not applicable to pure validation; operation-level CPU behavior is covered separately. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T25 List empty table | Empty table; CLI running. | Select list processes. | Output clearly says that no processes are present; no placeholder process or state is invented. | Remains idle. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T26 List populated table | Table contains several processes with distinct PIDs and different states, including one `RUNNING` process. Record the table. | Select list processes more than once. | Every stored PID and its exact current state name appear once per listing; no absent PID appears; listing does not mutate the table. | The original sole owner remains unchanged. | Passed; see [TEST_RESULTS.md](TEST_RESULTS.md). |
| T27 Optional history gate | Optional history is attempted only after every required core case has been executed successfully. | If history is then implemented, perform accepted and rejected operations and select menu option 10. | History output identifies operations in order and preserves all current states; lack of optional history does not block required menu operations. | CPU ownership follows the underlying operations; showing history itself changes nothing. | Not executed; optional and gated on completed core testing. |

## Test ownership

- `tests/test_state.c`: T23, T24, and focused legal/illegal validator cases.
- `tests/test_suspension_operations.c`: suspension, activation, both I/O-completion paths, invalid source states, and rejection without mutation.
- `tests/test_process_table.c`: creation, unique PIDs, search, capacity, admission, and table preservation.
- `tests/test_cpu_operations.c`: dispatch, CPU-busy rejection, I/O request, termination, and derived CPU ownership.
- `tests/test_integration.c`: T1–T6, missing-PID handling, CPU release, termination finality, and the invalid-source rejection matrix.
- `tests/cli_checks.sh`: T8, T12–T14, T25, T26, and command-level behavior against both the isolated CLI and production executable.

`make test` is the standard complete test command. It runs the focused suites, real integration suite, isolated CLI checks, and the same CLI checks against the production executable. `make sanitize` repeats the complete suite with AddressSanitizer and UndefinedBehaviorSanitizer. Focused test executables may also be run to diagnose a failure. Actual commands, environment, and results are recorded in [TEST_RESULTS.md](TEST_RESULTS.md).
