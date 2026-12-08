# Team Tasks and Ownership

The project has exactly two contributors. The approximate 70/30 split describes planned responsibility and integration effort; it is not a line-count target.

## youssefkasper — project leader, approximately 70%

Responsibilities:

- Project architecture and shared C interfaces
- Process table and fixed-size storage for up to 20 processes
- Unique PID validation and PID search
- Process creation and admission to active or suspended ready
- Dispatch and CPU-busy enforcement
- I/O requests from `RUNNING`
- Termination from `RUNNING`
- Command-line menu and robust input handling
- Process listing
- Optional transition history after the required functionality and tests work
- Makefile and build configuration
- Integration and integration testing
- Final build/run instructions and report coordination

Owned files:

- Shared headers under `include/`, after the interface contract is reviewed
- `src/process_table.c`
- `src/cpu_operations.c`
- `src/main.c`
- `src/cli.c`, if a separate CLI module is useful
- `src/history.c`, only if the optional feature is attempted
- `tests/test_process_table.c`
- `tests/test_cpu_operations.c`
- `tests/test_integration.c`
- `Makefile`
- General `README.md` and build/run documentation

Proposed implementation branches:

- `feature/shared-architecture`: reviewed shared types, structures, return values, and public prototypes
- `feature/process-cpu`: process table, creation/admission, dispatch, I/O request, termination, and their tests
- `feature/cli-integration`: menu, input handling, listing, integration tests, build instructions, and any approved optional history

## mouadamjar — approximately 30%

Responsibilities:

- State-name conversion for all seven states
- Single-authority legal-transition validation for exactly twelve transitions
- Suspension from active ready, running, and active blocked
- Activation of suspended ready and suspended blocked
- I/O completion for active blocked and suspended blocked
- Unit tests for state validation and suspension operations
- Focused documentation of the transition-validation approach

Owned files:

- `src/state.c`
- `src/suspension_operations.c`
- `tests/test_state.c`
- `tests/test_suspension_operations.c`
- His focused module documentation, proposed as `docs/STATE_VALIDATION.md`

Implementation branch:

- `feature/state-suspension`: state validation, state names, suspension/activation/I/O completion, tests, and focused documentation

## Dependencies and coordination

1. youssefkasper proposes the shared headers under `include/`. Both contributors review the interface contract before implementation depends on it.
2. youssefkasper coordinates every later shared-header change. mouadamjar must not duplicate the state enum, process structure, process-table structure, or return conventions inside his `.c` files.
3. `src/state.c` is the single authority for legal transitions. Operation modules may map a requested operation to a destination state, but must call the shared validator rather than maintain conflicting transition tables.
4. The process-table implementation owns stored process states and the shared state-change gate. CPU and suspension operations depend on that reviewed interface.
5. mouadamjar's suspension operations depend on the shared types, state validator, and process-table interface. They must use table state rather than a separate CPU flag.
6. youssefkasper's CLI and integration work depend on both the core process/CPU modules and mouadamjar's state/suspension modules.
7. Optional history is deferred until all required functionality works and the core test plan has been executed successfully.

The proposed implementation branches will be created from the latest `develop` when implementation begins; this setup run does not create them. Each implementation pull request targets `develop`.

## Integration responsibilities

youssefkasper owns the Makefile, integration work, integration tests, final build/run documentation, and report coordination. He reviews module interfaces and integration behavior, including CPU release and rejection-without-mutation guarantees. mouadamjar supplies focused tests and transition-validation documentation with his modules. Both contributors coordinate interface changes through the shared contract rather than editing each other's owned `.c` files.
