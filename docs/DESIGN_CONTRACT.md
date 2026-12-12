# Design Contract

This is the interface contract used by the completed implementation. youssefkasper coordinates the headers under `include/`; both contributors reviewed this contract before depending on it.

## Design rules

- Use C11 and a command-line interface.
- Keep exactly seven states and exactly twelve legal transitions.
- Store at most 20 processes in a fixed-size array. Terminated processes remain in the table and count toward its capacity.
- Keep the process table as the single source of truth for process states.
- Make `src/state.c` the single authority for transition legality. Operation modules may choose a requested destination for a command, but they must call the shared validator and must not maintain conflicting legal-transition tables.
- Route every post-creation state change through one process-table transition function. It validates before changing anything and enforces the single-CPU rule for entry into `RUNNING`.
- Derive the current CPU owner by searching the table for the `RUNNING` process. Do not maintain a separate CPU-owned flag or PID that could disagree with the table.
- Activation changes only the process state; it never calls dispatch.
- A rejected operation leaves the process state, table contents, and CPU condition unchanged.

## Shared headers

| Header | Contract owned there |
| --- | --- |
| `include/process.h` | Capacity, `ProcessState`, `Process`, `ProcessTable`, and `OperationResult` |
| `include/process_table.h` | Initialization, creation, admission, PID search, and the checked state-change gate |
| `include/state.h` | State-name conversion and legal-transition validation |
| `include/cpu_operations.h` | Dispatch, I/O request, termination, and derived CPU-owner lookup |
| `include/suspension_operations.h` | Suspend, activate, and I/O completion |
| `include/cli.h` | CLI entry point |
| `include/history.h` | Optional history interface only if that feature is attempted later |

youssefkasper owns these shared headers after review. mouadamjar includes them rather than redefining enums, structures, status values, or prototypes in his `.c` files.

## Shared types

The declarations use prefixed enum constants in C while `state_name` returns the required state names exactly:

```c
#include <stddef.h>

#define PROCESS_TABLE_CAPACITY 20

typedef enum {
    STATE_NEW,
    STATE_READY_ACTIVE,
    STATE_READY_SUSPENDED,
    STATE_RUNNING,
    STATE_BLOCKED_ACTIVE,
    STATE_BLOCKED_SUSPENDED,
    STATE_TERMINATED
} ProcessState;

typedef struct {
    int pid;
    ProcessState state;
} Process;

typedef struct {
    Process processes[PROCESS_TABLE_CAPACITY];
    size_t count;
} ProcessTable;

typedef enum {
    OPERATION_OK,
    OPERATION_DUPLICATE_PID,
    OPERATION_NOT_FOUND,
    OPERATION_TABLE_FULL,
    OPERATION_INVALID_TRANSITION,
    OPERATION_CPU_BUSY,
    OPERATION_INVALID_INPUT
} OperationResult;
```

`ProcessTable` uses fixed storage; implementation must not replace it with a dynamically growing collection. `count` is the number of created processes. Creation is the only operation that increases it, and no required operation removes a process.

## Public function prototypes

The initial public surface is intentionally small:

```c
#include <stdbool.h>

void process_table_init(ProcessTable *table);
OperationResult process_table_create(ProcessTable *table, int pid);
OperationResult process_table_admit(ProcessTable *table, int pid,
                                    ProcessState destination);
const Process *process_table_find(const ProcessTable *table, int pid);
OperationResult process_table_transition(ProcessTable *table, int pid,
                                         ProcessState destination);

const char *state_name(ProcessState state);
bool state_transition_is_legal(ProcessState source,
                               ProcessState destination);

OperationResult cpu_dispatch(ProcessTable *table, int pid);
OperationResult cpu_request_io(ProcessTable *table, int pid);
OperationResult cpu_terminate(ProcessTable *table, int pid);
const Process *cpu_owner(const ProcessTable *table);

OperationResult suspension_suspend(ProcessTable *table, int pid);
OperationResult suspension_activate(ProcessTable *table, int pid);
OperationResult suspension_complete_io(ProcessTable *table, int pid);

void cli_run(ProcessTable *table);
```

Each prototype belongs in its corresponding shared header with the necessary includes or forward declarations. `main` initializes one `ProcessTable` and passes it to `cli_run`; global process-table or CPU state is not part of the contract.

The optional history interface is deliberately deferred. If history is attempted after the required behavior works, youssefkasper will add its contract without changing transition rules.

## Module boundaries

### Process table — youssefkasper

`src/process_table.c` owns all direct writes to stored process states.

- `process_table_init` establishes an empty table.
- `process_table_create` rejects duplicate PIDs and a full table, then appends a process in `NEW`.
- `process_table_find` returns a read-only pointer for an existing PID or `NULL` for an absent PID. The implementation can use a private mutable search helper without exposing mutable process pointers to other modules.
- `process_table_admit` accepts only an existing `NEW` process and only `READY_ACTIVE` or `READY_SUSPENDED` as the requested admission destination, then delegates the state change to `process_table_transition`.
- `process_table_transition` finds the PID, calls `state_transition_is_legal`, checks CPU availability when the destination is `RUNNING`, and only then writes the new state.

For a dispatch request, legality is checked before CPU availability. Thus dispatching a process from a disallowed state is an invalid transition, while dispatching a `READY_ACTIVE` process during another process's execution is `OPERATION_CPU_BUSY`.

### State validation — mouadamjar

`src/state.c` implements the following and nothing that duplicates process storage:

- `state_name` converts the seven enum values to `NEW`, `READY_ACTIVE`, `READY_SUSPENDED`, `RUNNING`, `BLOCKED_ACTIVE`, `BLOCKED_SUSPENDED`, and `TERMINATED` exactly.
- `state_transition_is_legal` accepts only the twelve source/destination pairs in [REQUIREMENTS.md](REQUIREMENTS.md). All other pairs, including every outgoing pair from `TERMINATED`, are rejected.

The validation approach is documented in [STATE_VALIDATION.md](STATE_VALIDATION.md). The implementation uses a source-state switch; other modules must not copy it as a second authority.

### CPU operations — youssefkasper

`src/cpu_operations.c` implements:

- `cpu_dispatch`: request `READY_ACTIVE -> RUNNING`; the shared transition gate rejects a busy CPU.
- `cpu_request_io`: require a currently `RUNNING` process and request `RUNNING -> BLOCKED_ACTIVE`; other source states are rejected before mutation.
- `cpu_terminate`: request `RUNNING -> TERMINATED`.
- `cpu_owner`: scan the process table and return the read-only `RUNNING` process, or `NULL` when the CPU is idle.

There is no independent CPU flag to clear. Leaving `RUNNING` changes the sole state record, so the derived owner becomes `NULL`. Rejected operations do not change the owner.

### Suspension operations — mouadamjar

`src/suspension_operations.c` maps each command to a destination based on the current state, then calls the checked transition gate:

- Suspend: `READY_ACTIVE -> READY_SUSPENDED`, `RUNNING -> READY_SUSPENDED`, or `BLOCKED_ACTIVE -> BLOCKED_SUSPENDED`.
- Activate: `READY_SUSPENDED -> READY_ACTIVE` or `BLOCKED_SUSPENDED -> BLOCKED_ACTIVE`.
- Complete I/O: `BLOCKED_ACTIVE -> READY_ACTIVE` or `BLOCKED_SUSPENDED -> READY_SUSPENDED`.

Any other source state for the requested command is rejected without mutation. These command mappings do not replace or bypass `state_transition_is_legal`. Activation does not call `cpu_dispatch`.

### CLI and integration — youssefkasper

`src/main.c` owns program startup. `src/cli.c`, if used, owns the menu, complete-line input parsing, operation selection, acceptance/rejection messages, and process listing. The CLI rejects non-numeric input, trailing characters, out-of-range integers, and invalid menu choices without changing the table.

The CLI maps each `OperationResult` to a clear message. Core modules return status rather than terminating the program or printing competing error messages. Listing reads every stored PID and state from the table and prints a clear message when the table is empty.

`src/history.c` is optional, belongs to youssefkasper, and is attempted only after all required operations and tests work.

## Return and error conventions

- Return `OPERATION_OK` only after a requested operation has been accepted and any required state change is complete.
- Return `OPERATION_DUPLICATE_PID` when creation reuses an existing PID.
- Return `OPERATION_NOT_FOUND` when an operation references an absent PID.
- Return `OPERATION_TABLE_FULL` when creation is attempted with 20 stored processes.
- Return `OPERATION_INVALID_TRANSITION` for an unsupported source/destination pair or an operation that does not apply to the current state.
- Return `OPERATION_CPU_BUSY` only for an otherwise legal dispatch while another process is running.
- Use `OPERATION_INVALID_INPUT` at the input/operation boundary when a parsed value cannot be used. Menu syntax errors can be handled directly by the CLI with the same rejection-without-mutation guarantee.
- Search functions return `NULL` for no match. No operation reports failure through a valid `Process` pointer.
- Check every applicable condition before mutation. All non-`OK` returns leave the process state and table unchanged.

## Build and checks for implementation

The Makefile supports:

```sh
make
make test
make sanitize
make clean
```

Strict compilation flags:

```text
-std=c11 -Wall -Wextra -Wpedantic -Werror
```

`make` links the real production executable. `make test` runs the focused, real-module integration, isolated CLI, and production CLI checks. `make sanitize` runs the same complete suite with AddressSanitizer and UndefinedBehaviorSanitizer. The executed results are recorded in [TEST_RESULTS.md](TEST_RESULTS.md).

## Comment style

Keep comments sparse and purposeful. Do not narrate obvious statements or add repetitive section banners. When a design explanation is useful, write it in youssefkasper's first-person voice, for example: "I derive the CPU owner from the process table to avoid inconsistent CPU flags." Do not add generation notices, tool attribution, or automated-production headers.
