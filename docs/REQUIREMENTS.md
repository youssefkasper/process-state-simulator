# Requirements

## Project scope

Process State Transition Simulator is a C11 command-line application for an Operating Systems project. It models process states and transitions in memory using fixed-size storage. Development targets Arch Linux with GCC and Make. It does not manage real operating-system processes or devices.

The project has exactly two contributors: youssefkasper and mouadamjar. Their completed work and ownership boundaries are recorded in [TEAM_TASKS.md](TEAM_TASKS.md).

## Process states

The application simulates exactly these seven states:

| State | Meaning |
| --- | --- |
| `NEW` | The process has been created but has not been admitted. |
| `READY_ACTIVE` | The process is active and ready to be dispatched. |
| `READY_SUSPENDED` | The process is ready but suspended, so it cannot be dispatched until activated. |
| `RUNNING` | The process currently owns the single simulated CPU. |
| `BLOCKED_ACTIVE` | The process is active and waiting for an I/O event. |
| `BLOCKED_SUSPENDED` | The process is suspended and waiting for an I/O event. |
| `TERMINATED` | The process has finished; this state is final. |

## Legal transitions

Exactly the following twelve transitions are supported. No other source/destination pair is legal.

| # | From | To | Operation and required effect |
| --- | --- | --- | --- |
| 1 | `NEW` | `READY_ACTIVE` | Admit a new process as active ready. |
| 2 | `NEW` | `READY_SUSPENDED` | Admit a new process as suspended ready. |
| 3 | `READY_ACTIVE` | `RUNNING` | Dispatch only when no other process is running. |
| 4 | `RUNNING` | `BLOCKED_ACTIVE` | Request I/O and release the CPU. |
| 5 | `BLOCKED_ACTIVE` | `READY_ACTIVE` | Complete the I/O event. |
| 6 | `READY_ACTIVE` | `READY_SUSPENDED` | Suspend an active-ready process. |
| 7 | `RUNNING` | `READY_SUSPENDED` | Suspend the running process and release the CPU. |
| 8 | `BLOCKED_ACTIVE` | `BLOCKED_SUSPENDED` | Suspend an active-blocked process. |
| 9 | `READY_SUSPENDED` | `READY_ACTIVE` | Activate a suspended-ready process without dispatching it. |
| 10 | `BLOCKED_SUSPENDED` | `BLOCKED_ACTIVE` | Activate a suspended-blocked process. |
| 11 | `BLOCKED_SUSPENDED` | `READY_SUSPENDED` | Complete I/O while keeping the process suspended. |
| 12 | `RUNNING` | `TERMINATED` | Terminate the running process and release the CPU. |

## Mandatory invariants and behavior

- Create every process with a unique PID and initial state `NEW`.
- Store at most 20 processes in a fixed-size array.
- Reject duplicate PIDs without adding or changing a process.
- Reject every operation that uses a nonexistent PID.
- Reject every transition not listed in the legal-transition table.
- Validate before mutation: every rejected operation leaves the previous state unchanged.
- Allow at most one process to be `RUNNING`.
- Reject a second dispatch while the CPU is busy, leaving the requesting process `READY_ACTIVE`.
- Release the CPU whenever `RUNNING` is left through an I/O request, suspension, or termination.
- Derive CPU ownership from the process table rather than keeping an independent CPU flag.
- Do not dispatch automatically when a process is activated.
- Keep `TERMINATED` final, with no outgoing transitions.
- List every PID and its current state, including clear output for an empty table.
- Print clear acceptance and rejection messages for operations.
- Keep transition history optional and attempt it only after the required operations work and their tests have been executed successfully.

The state-validation module is the single authority for transition legality. The process table is the single source of truth for current states. The interface and module rules are defined in [DESIGN_CONTRACT.md](DESIGN_CONTRACT.md).

## Menu

The expected command-line menu is:

```text
1. Create process
2. Admit process
3. Dispatch process
4. Request I/O
5. Complete I/O event
6. Suspend process
7. Activate process
8. Terminate process
9. List processes
10. Show transition history, optional
0. Exit
```

Admit must allow the two legal admission destinations. Suspend, activate, and complete I/O must select only the transition appropriate to the process's current state. Menu option 10 is not required until the optional history feature is attempted.

## Input handling

The CLI must reject invalid menu choices, non-numeric input, invalid numeric values, and numeric input with trailing characters. It must recover cleanly without crashing or changing process state. PID parsing must consume the complete input and handle values outside the supported integer range.

## Exclusions

Do not add any of the following:

- Real operating-system process creation or control
- `fork()`, `kill()`, or kernel modifications
- Real disk or device I/O
- GUI or animation
- Database or networking
- Multithreading
- Preemption or time slices
- Priority scheduling
- Advanced scheduling algorithms
- Additional states or transitions
- Web, Jakarta EE, login, or hospital-system functionality

## Build requirements for implementation

The Makefile provides `make`, `make test`, `make sanitize`, and `make clean`. The strict compilation flags are:

```text
-std=c11 -Wall -Wextra -Wpedantic -Werror
```

`make sanitize` enables AddressSanitizer and UndefinedBehaviorSanitizer with frame pointers. The recorded sanitizer results in [TEST_RESULTS.md](TEST_RESULTS.md) come from an actual execution of that target.

## Deliverables

The completed project includes:

- All necessary `.c` and `.h` files
- A Makefile supporting the documented build, test, sanitizer, and clean commands
- Build and run instructions
- Tests and truthful results from executed tests
- A report of approximately 4–6 pages covering background, state definitions, transition rules, system design, detailed design, testing results, and conclusions
- Genuine terminal evidence from the environment actually used, including normal, suspended, CPU-busy rejection, and invalid-operation paths
- A truthful contribution section covering only youssefkasper and mouadamjar

[REPORT_CHECKLIST.md](REPORT_CHECKLIST.md) records the submission checklist and instructor-confirmation items. [TEST_PLAN.md](TEST_PLAN.md) defines the test cases, and [TEST_RESULTS.md](TEST_RESULTS.md) records actual results. The report is in [REPORT.md](REPORT.md), and [DEMO_GUIDE.md](DEMO_GUIDE.md) provides the paths for capturing genuine terminal screenshots. Instructor confirmation and the team's own screenshots remain external submission actions.
