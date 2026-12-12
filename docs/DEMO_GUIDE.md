# Demonstration Guide

Use this guide on the team's own machine to capture genuine terminal evidence. Do not reuse the output as evidence for a different distribution. Record the environment first:

```sh
cat /etc/os-release
gcc --version
make --version
make clean
make
make test
```

Start the real application with:

```sh
./build/process_state_simulator
```

Each scenario below starts a fresh program. The blocks are menu inputs, not shell commands. Keep the terminal output visible in the screenshots.

## 1. Normal path

Purpose: show creation, active admission, dispatch, termination, and the final stored state.

```text
1
101
2
101
1
3
101
8
101
9
0
```

Expected key output:

```text
Created process 101 in state NEW.
Accepted: PID 101: NEW -> READY_ACTIVE
Accepted: PID 101: READY_ACTIVE -> RUNNING
Accepted: PID 101: RUNNING -> TERMINATED
PID 101: TERMINATED
```

## 2. Suspended and suspended-blocked path

Purpose: show that a suspended-ready process cannot dispatch, activation does not dispatch automatically, and I/O completion preserves suspension.

```text
1
202
2
202
1
6
202
3
202
7
202
3
202
4
202
6
202
5
202
7
202
9
0
```

Expected key transitions:

```text
Accepted: PID 202: READY_ACTIVE -> READY_SUSPENDED
Rejected: transition is not allowed for PID 202.
Accepted: PID 202: READY_SUSPENDED -> READY_ACTIVE
Accepted: PID 202: READY_ACTIVE -> RUNNING
Accepted: PID 202: RUNNING -> BLOCKED_ACTIVE
Accepted: PID 202: BLOCKED_ACTIVE -> BLOCKED_SUSPENDED
Accepted: PID 202: BLOCKED_SUSPENDED -> READY_SUSPENDED
Accepted: PID 202: READY_SUSPENDED -> READY_ACTIVE
PID 202: READY_ACTIVE
```

## 3. CPU-busy rejection

Purpose: show that only one process can be `RUNNING` and that rejection leaves the second process ready.

```text
1
301
2
301
1
1
302
2
302
1
3
301
3
302
9
0
```

Expected key output:

```text
Accepted: PID 301: READY_ACTIVE -> RUNNING
Rejected: CPU is busy; PID 302 was not dispatched.
PID 301: RUNNING
PID 302: READY_ACTIVE
```

## 4. Invalid operation and state preservation

Purpose: show rejection from `NEW` followed by an unchanged listing.

```text
1
401
3
401
9
0
```

Expected key output:

```text
Created process 401 in state NEW.
Rejected: transition is not allowed for PID 401.
PID 401: NEW
```

## 5. CPU release after I/O request

Purpose: demonstrate that another ready process can dispatch after the running process requests I/O.

```text
1
501
2
501
1
1
502
2
502
1
3
501
4
501
3
502
9
0
```

Expected key output:

```text
Accepted: PID 501: RUNNING -> BLOCKED_ACTIVE
Accepted: PID 502: READY_ACTIVE -> RUNNING
PID 501: BLOCKED_ACTIVE
PID 502: RUNNING
```

## Evidence checklist

Capture clear screenshots showing:

- Normal transitions and termination
- Suspension, rejected suspended dispatch, activation, and suspended-blocked completion
- CPU-busy rejection with PID 302 still `READY_ACTIVE`
- Invalid dispatch with PID 401 still `NEW`
- CPU release through successful dispatch after an I/O request
- The actual `make test` summary and distribution information

The automated integration suite additionally checks CPU release after running-process suspension and termination. Optional history is not demonstrated because it is not included in the project.
