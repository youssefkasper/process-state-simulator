# State validation

`src/state.c` is the single authority for process state names and legal transitions. `state_transition_is_legal` accepts only the twelve pairs listed in `REQUIREMENTS.md`; every other pair, including all transitions out of `TERMINATED`, is rejected. Invalid enum values produce `UNKNOWN` names and are not legal transition sources.

Operation modules choose a destination from the current state and submit the change through `process_table_transition`. That function validates before changing the process table, preserving the table on rejection. Suspension supports:

- Suspend: `READY_ACTIVE` or `RUNNING` to `READY_SUSPENDED`; `BLOCKED_ACTIVE` to `BLOCKED_SUSPENDED`.
- Activate: `READY_SUSPENDED` to `READY_ACTIVE`; `BLOCKED_SUSPENDED` to `BLOCKED_ACTIVE`. Activation does not dispatch.
- Complete I/O: `BLOCKED_ACTIVE` to `READY_ACTIVE`; `BLOCKED_SUSPENDED` to `READY_SUSPENDED`.
