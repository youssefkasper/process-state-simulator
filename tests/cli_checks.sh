#!/bin/sh

set -u

if [ "$#" -ne 2 ]; then
    printf 'Usage: %s CLI_TEST_EXECUTABLE OUTPUT_DIRECTORY\n' "$0" >&2
    exit 2
fi

cli=$1
output_dir=$2
if [ ! -x "$cli" ]; then
    printf 'Missing CLI test executable: %s\n' "$cli" >&2
    exit 2
fi
mkdir -p "$output_dir" || exit 1

scenarios=0
assertions=0
failures=0

run_case()
{
    name=$1
    input=$2
    shift 2
    scenarios=$((scenarios + 1))
    failures_before=$failures
    output=$(printf '%s' "$input" | "$cli" 2>&1)
    status=$?
    printf '%s\n' "$output" > "$output_dir/$name.out"

    assertions=$((assertions + 1))
    if [ "$status" -ne 0 ]; then
        printf 'FAIL %s: exit status %d\n' "$name" "$status" >&2
        failures=$((failures + 1))
    fi

    for expected in "$@"; do
        assertions=$((assertions + 1))
        case $expected in
        !*)
            text=${expected#!}
            case $output in
            *"$text"*)
                printf 'FAIL %s: unexpected text present: %s\n' "$name" "$text" >&2
                failures=$((failures + 1))
                ;;
            esac
            ;;
        *)
            case $output in
            *"$expected"*)
                ;;
            *)
                printf 'FAIL %s: expected text missing: %s\n' "$name" "$expected" >&2
                failures=$((failures + 1))
                ;;
            esac
            ;;
        esac
    done

    if [ "$failures" -eq "$failures_before" ]; then
        printf 'ok %d - %s\n' "$scenarios" "$name"
    else
        printf 'not ok %d - %s\n' "$scenarios" "$name"
    fi
}

run_case empty-list-and-exit '9
0
' 'No processes are present.' 'Exiting.' '!Show transition history'
run_case invalid-menu-negative '-1
9
0
' 'Invalid menu choice.' 'No processes are present.'
run_case invalid-menu-eleven '11
9
0
' 'Invalid menu choice.' 'No processes are present.'
run_case invalid-menu-large '999
9
0
' 'Invalid menu choice.' 'No processes are present.'
run_case nonnumeric-menu 'abc
9
0
' 'Invalid numeric input.' 'No processes are present.'
run_case nonnumeric-pid '1
abc
9
0
' 'Invalid numeric input.' 'No processes are present.'
run_case numeric-prefix '12abc
9
0
' 'Invalid numeric input.' 'No processes are present.'
run_case decimal-menu '1.5
9
0
' 'Invalid numeric input.' 'No processes are present.'
run_case blank-menu '
9
0
' 'Invalid numeric input.' 'No processes are present.'
whitespace='   '
run_case whitespace-menu "$whitespace
9
0
" 'Invalid numeric input.' 'No processes are present.'
run_case out-of-range-menu '999999999999999999999999999999
9
0
' 'Invalid numeric input.' 'No processes are present.'
run_case out-of-range-pid '1
999999999999999999999999999999
9
0
' 'Invalid numeric input.' 'No processes are present.'

overlong=
i=0
while [ "$i" -lt 300 ]; do
    overlong="${overlong}x"
    i=$((i + 1))
done
run_case overlong-recovery "$overlong
1
300
9
0
" 'Input is too long.' 'Created process 300 in state NEW.' 'PID 300: NEW'

run_case create-success '1
7
9
0
' 'Created process 7 in state NEW.' 'PID 7: NEW'
run_case duplicate-pid '1
7
1
7
9
0
' 'Rejected: PID 7 already exists.' 'PID 7: NEW'
run_case admit-active '1
1
2
1
1
9
0
' 'Accepted: PID 1: NEW -> READY_ACTIVE' 'PID 1: READY_ACTIVE'
run_case admit-suspended '1
2
2
2
2
9
0
' 'Accepted: PID 2: NEW -> READY_SUSPENDED' 'PID 2: READY_SUSPENDED'
run_case invalid-admission-choice '1
3
2
3
3
9
0
' 'Invalid admission choice.' 'PID 3: NEW' '!Accepted: PID 3:'
run_case dispatch-and-cpu-busy '1
1
2
1
1
1
2
2
2
1
3
1
3
2
9
0
' 'Accepted: PID 1: READY_ACTIVE -> RUNNING' 'Rejected: CPU is busy; PID 2 was not dispatched.' 'PID 1: RUNNING' 'PID 2: READY_ACTIVE'
run_case io-request '1
20
2
20
1
3
20
4
20
9
0
' 'Accepted: PID 20: RUNNING -> BLOCKED_ACTIVE' 'PID 20: BLOCKED_ACTIVE'
run_case terminate '1
21
2
21
1
3
21
8
21
9
0
' 'Accepted: PID 21: RUNNING -> TERMINATED' 'PID 21: TERMINATED'
run_case suspend '1
22
2
22
1
6
22
9
0
' 'Accepted: PID 22: READY_ACTIVE -> READY_SUSPENDED' 'PID 22: READY_SUSPENDED'
run_case activate '1
23
2
23
2
7
23
9
0
' 'Accepted: PID 23: READY_SUSPENDED -> READY_ACTIVE' 'PID 23: READY_ACTIVE'
run_case complete-io '1
24
2
24
1
3
24
4
24
5
24
9
0
' 'Accepted: PID 24: BLOCKED_ACTIVE -> READY_ACTIVE' 'PID 24: READY_ACTIVE'
run_case populated-listing '1
1
1
2
2
2
1
1
3
2
3
2
1
4
2
4
1
3
4
8
4
1
5
2
5
1
3
5
4
5
1
6
2
6
1
3
6
4
6
6
6
1
7
2
7
1
3
7
9
0
' 'PID 1: NEW' 'PID 2: READY_ACTIVE' 'PID 3: READY_SUSPENDED' 'PID 4: TERMINATED' 'PID 5: BLOCKED_ACTIVE' 'PID 6: BLOCKED_SUSPENDED' 'PID 7: RUNNING'
run_case nonexistent-pid '3
404
9
0
' 'Rejected: PID 404 does not exist.' 'No processes are present.'
run_case invalid-operation-preserves-state '1
31
6
31
9
0
' 'Rejected: transition is not allowed for PID 31.' 'PID 31: NEW'
run_case normal-exit '0
' 'Exiting.' '!End of input.'
run_case eof-empty '' 'End of input. Exiting.'
run_case eof-during-pid '1
' 'End of input. Exiting.'
run_case exit-without-newline '0' 'Exiting.' '!Input is too long.'

printf 'CLI checks: %d scenarios, %d assertions, %d failures\n' "$scenarios" "$assertions" "$failures"
[ "$failures" -eq 0 ]
