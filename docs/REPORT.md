# Process State Transition Simulator

**Operating Systems Project Report**  
**Team:** youssefkasper and mouadamjar  
**Language and tools:** C11, GCC, GNU Make  
**Development platform:** Arch Linux  
**Date:** 13 December 2026

## 1. Background and objective

Processes in an operating system move between states as they are admitted, selected for the CPU, wait for events, suspended, activated, and terminated. This project represents that behavior with a small command-line state-machine simulator. It does not create real Linux processes or perform real device I/O. Instead, the user controls simulated processes through menu operations and observes whether each requested transition is accepted.

The main objective is correctness of the transition rules. A command is not sufficient by itself to change a state: the current state must allow the requested transition. The program must also enforce a single simulated CPU, preserve the previous state after rejection, provide clear output, and store processes without dynamic memory.

The finished application supports a fixed table of 20 processes. Each entry contains a PID and one current state. Terminated processes remain in the table, so the storage history needed for demonstration is preserved and they continue to count toward capacity.

## 2. State definitions

The simulator uses exactly seven states, represented by the `ProcessState` enumeration.

| State | Meaning |
| --- | --- |
| `NEW` | The process has been created but has not been admitted. |
| `READY_ACTIVE` | The process is ready and may be dispatched when the CPU is free. |
| `READY_SUSPENDED` | The process is ready but suspended and must be activated before dispatch. |
| `RUNNING` | The process currently owns the single simulated CPU. |
| `BLOCKED_ACTIVE` | The process is active and waiting for an I/O event. |
| `BLOCKED_SUSPENDED` | The process is suspended and is also waiting for an I/O event. |
| `TERMINATED` | The process has finished; this state is final. |

Active and suspended states differ in eligibility for CPU-related activity. Ready and blocked states differ in whether the process is waiting for an event. These distinctions are important for the suspended-blocked path: completing I/O changes the blocked condition but does not activate the process.

## 3. Transition rules

Exactly the following twelve transitions are accepted. All other source/destination pairs are illegal.

| No. | Source | Destination | User operation or event |
| --- | --- | --- | --- |
| 1 | `NEW` | `READY_ACTIVE` | Admit active |
| 2 | `NEW` | `READY_SUSPENDED` | Admit suspended |
| 3 | `READY_ACTIVE` | `RUNNING` | Dispatch if the CPU is idle |
| 4 | `RUNNING` | `BLOCKED_ACTIVE` | Request I/O and release the CPU |
| 5 | `BLOCKED_ACTIVE` | `READY_ACTIVE` | Complete I/O |
| 6 | `READY_ACTIVE` | `READY_SUSPENDED` | Suspend ready |
| 7 | `RUNNING` | `READY_SUSPENDED` | Suspend running and release the CPU |
| 8 | `BLOCKED_ACTIVE` | `BLOCKED_SUSPENDED` | Suspend blocked |
| 9 | `READY_SUSPENDED` | `READY_ACTIVE` | Activate ready without dispatching |
| 10 | `BLOCKED_SUSPENDED` | `BLOCKED_ACTIVE` | Activate blocked |
| 11 | `BLOCKED_SUSPENDED` | `READY_SUSPENDED` | Complete I/O while remaining suspended |
| 12 | `RUNNING` | `TERMINATED` | Terminate and release the CPU |

The CPU rule adds one condition to transition 3: even though `READY_ACTIVE -> RUNNING` is legal, it is rejected with `OPERATION_CPU_BUSY` if another process is already running. Legality is checked before CPU availability, so a dispatch from a disallowed source is reported as an invalid transition rather than a busy-CPU condition.

## 4. System design

The implementation is divided into small modules with one authority for each important rule.

### Process table

`ProcessTable` contains a fixed array of 20 `Process` structures and a `count` field. It is the single source of truth for PIDs and current states. Creation rejects duplicate PIDs and a full table. Search returns a read-only pointer to the stored process or `NULL` when no match exists.

All post-creation state changes pass through `process_table_transition`. This function finds the process, calls the legal-transition validator, checks CPU availability for entry into `RUNNING`, and writes the new state only after every check succeeds. This order provides rejection without partial mutation.

Admission additionally requires the current state to be `NEW`. This command-specific check is necessary because the two admission destinations can also be reached from other states by different operations. For example, `RUNNING -> READY_SUSPENDED` is legal for suspension but must not be performed through the admission command.

### State validation

`src/state.c` converts every enumeration value to its exact display name and uses a switch on the source state to accept only the twelve approved pairs. Invalid enumeration values have the name `UNKNOWN` and are not legal sources. No other module keeps a second legal-transition table.

### CPU and suspension operations

CPU functions request dispatch, I/O, or termination through the shared transition gate. I/O request checks that the process is currently `RUNNING`; otherwise a legal pair belonging to another command could be reused incorrectly. The CPU owner is derived by scanning the process table for `STATE_RUNNING`. There is no separate CPU flag or stored running PID, so leaving `RUNNING` automatically releases the CPU.

Suspension functions inspect the current state, select the appropriate destination, and call the same transition gate. Activation never calls dispatch. I/O completion maps active blocked to active ready and suspended blocked to suspended ready.

### Command-line interface

The CLI reads complete lines with `fgets` and converts integers with `strtol`. It rejects blank input, non-numeric input, trailing characters, values outside the supported integer range, and overlong lines. After an error, the menu remains usable and no process changes. Accepted transitions print the old and new states; rejected operations print a specific reason where applicable. Listing displays every stored PID and state or a clear empty-table message.

## 5. Build and use

The project uses GCC and GNU Make with strict C11 warnings treated as errors. On Arch Linux, the required packages can be installed with `sudo pacman -S --needed base-devel git`.

```sh
make
./build/process_state_simulator
```

The complete verification commands are:

```sh
make test
make sanitize
make clean
```

The menu provides create, admit, dispatch, request I/O, complete I/O, suspend, activate, terminate, list, and exit. Optional transition history was not added because it is not required and the basic transition model is the project priority.

## 6. Testing and results

Testing was divided into focused module tests and real production integration. Focused process-table, CPU, and isolated CLI tests use configurable doubles to control validator behavior and verify module boundaries. The state tests use the real validator. The integration executable and the production CLI checks link the real state and suspension implementations.

The recorded build and test environment was Debian GNU/Linux 12 x86_64 with GCC 12.2.0 and GNU Make 4.3. This environment is identified explicitly and is not presented as Arch or Ubuntu evidence.

| Test layer | Result |
| --- | --- |
| Process table | 14 tests, 202 assertions, 0 failures |
| CPU operations | 11 tests, 85 assertions, 0 failures |
| State validation | Seven names and all 49 ordered pairs checked; 0 failures |
| Suspension operations | Accepted and rejected mappings checked; 0 failures |
| Real integration | 12 tests, 286 assertions, 0 failures |
| Isolated CLI | 31 scenarios, 101 assertions, 0 failures |
| Production CLI | 31 scenarios, 101 assertions, 0 failures |

All six required scenarios passed:

- **T1 Normal path:** creation, active admission, dispatch, and termination succeeded; the CPU became idle.
- **T2 I/O path:** a running process became active blocked, released the CPU, and returned to active ready after completion.
- **T3 Suspend and activate:** dispatch was rejected while suspended ready; activation allowed a later dispatch.
- **T4 Suspended blocked:** I/O, suspension, completion, and activation produced the four required states in order.
- **T5 CPU rule:** dispatching a second ready process was rejected while the first remained the sole running process.
- **T6 Invalid operation:** dispatch from `NEW` and `TERMINATED` was rejected without changing either state.

Additional integration checks cover every operation from every disallowed source state, complete table preservation, missing PIDs, finality of termination, activation without execution, and successful dispatch of another process after each way of leaving `RUNNING`.

The full suite was also run with AddressSanitizer and UndefinedBehaviorSanitizer. It passed without sanitizer diagnostics. Final integration found and corrected two command-source defects: admission from non-`NEW` states and I/O request from a non-running suspended-blocked state. Regression tests now cover both cases.

## 7. Team contributions

**youssefkasper** led the architecture and integration work: shared interfaces, fixed process storage, creation and admission, CPU operations, command-line input and output, process listing, Makefile configuration, integration tests, production CLI verification, final command-source fixes, and submission documentation.

**mouadamjar** implemented state-name conversion and legal-transition validation, suspension, activation, both I/O-completion paths, focused unit tests, state-validation documentation, and focused continuous-integration checks.

The approximate 70/30 division describes responsibility and integration effort rather than lines of code. The work was submitted through separate feature branches and pull requests, then reviewed and tested together. Both contributors' production modules are linked into the final executable.

## 8. Submission notes and conclusion

The source assignment describes a five-person team and Ubuntu terminal evidence, while this implementation has exactly two contributors and uses Arch Linux for development. These deviations require instructor confirmation. Genuine terminal screenshots must be captured on the team's own machine using the supplied demonstration guide; automated output from another distribution is not substituted for that evidence.

The finished simulator meets the technical scope of the assignment. It implements exactly seven states and twelve transitions, enforces unique PIDs and one running process, preserves state after rejected operations, provides a robust command-line menu, and includes repeatable unit, integration, CLI, and sanitizer checks. The design remains simple: fixed storage, small functions, one transition authority, and no real process control or advanced scheduling. This makes the state model easy to demonstrate, test, and explain.
