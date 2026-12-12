# Process State Transition Simulator

A two-person Operating Systems project implementing a C11 command-line simulator for the seven-state process transition model. The program stores up to 20 simulated processes in a fixed-size array and supports admission, dispatch, I/O events, suspension, activation, termination, and process listing. It simulates state transitions only; it does not create or control real operating-system processes.

## Features

- Exactly seven states and twelve legal transitions
- Unique PIDs and a fixed process-table capacity of 20
- Admission restricted to `NEW` processes
- One simulated CPU, with at most one `RUNNING` process
- Validation before mutation, so rejected operations preserve the table
- Complete-line input parsing with recovery from invalid and overlong input
- Clear acceptance, rejection, and process-listing output
- Focused unit tests, real-module integration tests, and scripted CLI checks
- Optional AddressSanitizer and UndefinedBehaviorSanitizer checks

Transition history is optional in the assignment and is not included. The required menu operations are complete.

## Development environment

The chosen development platform is **Arch Linux with GCC and GNU Make**, using C11. On a fresh Arch installation, install the required tools with:

```sh
sudo pacman -S --needed base-devel git
```

The original assignment requests Ubuntu terminal evidence. The team must confirm with the instructor whether Arch evidence is acceptable; Arch output must not be described as Ubuntu output.

## Build and run

From the repository root:

```sh
make
./build/process_state_simulator
```

The build uses these strict flags:

```text
-std=c11 -Wall -Wextra -Wpedantic -Werror
```

The menu is:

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
0. Exit
```

A process is created in `NEW`. Admission offers `READY_ACTIVE` or `READY_SUSPENDED`. Every accepted transition prints its old and new states. See [REQUIREMENTS.md](docs/REQUIREMENTS.md) for the complete transition table and [DEMO_GUIDE.md](docs/DEMO_GUIDE.md) for reproducible demonstration paths.

## Test and clean

```sh
make test
make sanitize
make clean
```

`make test` builds the real application and runs:

- Process-table unit tests
- CPU-operation unit tests
- State-name and exhaustive 49-pair transition-validation tests
- Suspension, activation, and I/O-completion tests
- Twelve real-module integration tests, including T1–T6 and every invalid source state for every operation
- Thirty-one isolated CLI scenarios
- The same thirty-one CLI scenarios against `build/process_state_simulator`

`make sanitize` runs the complete suite in `build/sanitize/` with AddressSanitizer and UndefinedBehaviorSanitizer. `make clean` removes all generated build files.

The latest recorded results are in [TEST_RESULTS.md](docs/TEST_RESULTS.md). Test doubles under `tests/support/` are linked only into focused test executables; the production application and real integration test use `src/state.c` and `src/suspension_operations.c`.

## Source layout

```text
include/
    process.h
    process_table.h
    state.h
    cpu_operations.h
    suspension_operations.h
    cli.h
src/
    main.c
    cli.c
    process_table.c
    cpu_operations.c
    state.c
    suspension_operations.c
tests/
    test_process_table.c
    test_cpu_operations.c
    test_state.c
    test_suspension_operations.c
    test_integration.c
    cli_checks.sh
    support/
docs/
Makefile
README.md
```

## Design summary

`ProcessTable` is the single source of truth for process states. `src/state.c` is the single authority for transition legality. Every post-creation mutation passes through `process_table_transition`, which validates the transition before changing the table and rejects entry into `RUNNING` while another process owns the CPU. CPU ownership is derived by scanning for the `RUNNING` process, so there is no independent CPU flag that can become inconsistent.

See [DESIGN_CONTRACT.md](docs/DESIGN_CONTRACT.md) for interfaces and module boundaries and [STATE_VALIDATION.md](docs/STATE_VALIDATION.md) for the transition-validation approach.

## Team contributions

| Contributor | Completed responsibility |
| --- | --- |
| youssefkasper | Architecture, shared interfaces, process table, CPU operations, CLI, process listing, build configuration, integration, integration and CLI testing, command-source fixes, and final documentation |
| mouadamjar | State names, legal-transition validation, suspension, activation, I/O completion, related unit tests, validation documentation, and focused CI |

The approximately 70/30 division describes responsibility and integration effort, not lines of code. Both modules were reviewed and tested together through pull requests. See [TEAM_TASKS.md](docs/TEAM_TASKS.md) for ownership details.

## Documentation and submission

- [Project report](docs/REPORT.md)
- [Requirements](docs/REQUIREMENTS.md)
- [Design contract](docs/DESIGN_CONTRACT.md)
- [Test plan](docs/TEST_PLAN.md)
- [Recorded test results](docs/TEST_RESULTS.md)
- [Demonstration guide](docs/DEMO_GUIDE.md)
- [Report and submission checklist](docs/REPORT_CHECKLIST.md)
- [Git workflow](docs/GIT_WORKFLOW.md)

The remaining submission actions are to capture genuine terminal screenshots using the demonstration guide and confirm the two-person team and Arch evidence with the instructor. No screenshots or instructor approval are fabricated in this repository.

## Collaboration

`main` contains reviewed releases and `develop` is the integration branch. Feature branches target `develop` through pull requests. youssefkasper reviews and controls merging. See [GIT_WORKFLOW.md](docs/GIT_WORKFLOW.md) for the working procedure.
