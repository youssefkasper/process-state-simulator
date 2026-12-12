#include "cpu_operations.h"
#include "process_table.h"
#include "suspension_operations.h"

#include <stdio.h>

static int tests_run;
static int assertions_run;
static int failed_tests;

#define ASSERT(condition)                                                     \
    do {                                                                      \
        ++assertions_run;                                                     \
        if (!(condition)) {                                                   \
            fprintf(stderr, "Assertion failed at %s:%d: %s\n",             \
                    __FILE__, __LINE__, #condition);                          \
            ++failed_tests;                                                   \
            return;                                                           \
        }                                                                     \
    } while (0)

static int tables_equal(const ProcessTable *left, const ProcessTable *right)
{
    size_t i;

    if (left->count != right->count) {
        return 0;
    }
    for (i = 0; i < PROCESS_TABLE_CAPACITY; ++i) {
        if (left->processes[i].pid != right->processes[i].pid ||
            left->processes[i].state != right->processes[i].state) {
            return 0;
        }
    }
    return 1;
}

static OperationResult create_admitted(ProcessTable *table, int pid,
                                       ProcessState destination)
{
    OperationResult result = process_table_create(table, pid);

    if (result != OPERATION_OK) {
        return result;
    }
    return process_table_admit(table, pid, destination);
}

static OperationResult create_ready(ProcessTable *table, int pid)
{
    return create_admitted(table, pid, STATE_READY_ACTIVE);
}

static OperationResult create_running(ProcessTable *table, int pid)
{
    OperationResult result = create_ready(table, pid);

    if (result != OPERATION_OK) {
        return result;
    }
    return cpu_dispatch(table, pid);
}

static OperationResult prepare_state(ProcessTable *table, ProcessState state)
{
    OperationResult result;

    process_table_init(table);
    switch (state) {
    case STATE_NEW:
        return process_table_create(table, 1);
    case STATE_READY_ACTIVE:
        return create_ready(table, 1);
    case STATE_READY_SUSPENDED:
        return create_admitted(table, 1, STATE_READY_SUSPENDED);
    case STATE_RUNNING:
        return create_running(table, 1);
    case STATE_BLOCKED_ACTIVE:
        result = create_running(table, 1);
        if (result != OPERATION_OK) {
            return result;
        }
        return cpu_request_io(table, 1);
    case STATE_BLOCKED_SUSPENDED:
        result = create_running(table, 1);
        if (result != OPERATION_OK) {
            return result;
        }
        result = cpu_request_io(table, 1);
        if (result != OPERATION_OK) {
            return result;
        }
        return suspension_suspend(table, 1);
    case STATE_TERMINATED:
        result = create_running(table, 1);
        if (result != OPERATION_OK) {
            return result;
        }
        return cpu_terminate(table, 1);
    default:
        return OPERATION_INVALID_INPUT;
    }
}

static void check_invalid_operation(OperationResult (*operation)(ProcessTable *, int),
                                    ProcessState source)
{
    ProcessTable table;
    ProcessTable before;
    const Process *owner_before;
    OperationResult result;

    ASSERT(prepare_state(&table, source) == OPERATION_OK);
    before = table;
    owner_before = cpu_owner(&table);
    result = operation(&table, 1);
    if (result != OPERATION_INVALID_TRANSITION) {
        fprintf(stderr, "Unexpected result %d for source state %d\n",
                result, source);
    }
    ASSERT(result == OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(cpu_owner(&table) == owner_before);
}

static void test_t1_normal_path(void)
{
    ProcessTable table;

    process_table_init(&table);
    ASSERT(cpu_owner(&table) == NULL);
    ASSERT(process_table_create(&table, 1) == OPERATION_OK);
    ASSERT(table.count == 1);
    ASSERT(process_table_find(&table, 1)->state == STATE_NEW);
    ASSERT(process_table_admit(&table, 1, STATE_READY_ACTIVE) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_READY_ACTIVE);
    ASSERT(cpu_owner(&table) == NULL);
    ASSERT(cpu_dispatch(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_RUNNING);
    ASSERT(cpu_owner(&table) == process_table_find(&table, 1));
    ASSERT(cpu_terminate(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_TERMINATED);
    ASSERT(cpu_owner(&table) == NULL);
    ASSERT(table.count == 1);
}

static void test_t2_io_path(void)
{
    ProcessTable table;

    process_table_init(&table);
    ASSERT(create_running(&table, 1) == OPERATION_OK);
    ASSERT(cpu_owner(&table) == process_table_find(&table, 1));
    ASSERT(cpu_request_io(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_BLOCKED_ACTIVE);
    ASSERT(cpu_owner(&table) == NULL);
    ASSERT(suspension_complete_io(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_READY_ACTIVE);
    ASSERT(cpu_owner(&table) == NULL);
}

static void test_t3_suspend_and_activate(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(create_ready(&table, 1) == OPERATION_OK);
    ASSERT(suspension_suspend(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_READY_SUSPENDED);
    ASSERT(cpu_owner(&table) == NULL);
    before = table;
    ASSERT(cpu_dispatch(&table, 1) == OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(suspension_activate(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_READY_ACTIVE);
    ASSERT(cpu_owner(&table) == NULL);
    ASSERT(cpu_dispatch(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_RUNNING);
    ASSERT(cpu_owner(&table) == process_table_find(&table, 1));
}

static void test_t4_suspended_blocked(void)
{
    ProcessTable table;

    process_table_init(&table);
    ASSERT(create_running(&table, 1) == OPERATION_OK);
    ASSERT(cpu_request_io(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_BLOCKED_ACTIVE);
    ASSERT(cpu_owner(&table) == NULL);
    ASSERT(suspension_suspend(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_BLOCKED_SUSPENDED);
    ASSERT(suspension_complete_io(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_READY_SUSPENDED);
    ASSERT(cpu_owner(&table) == NULL);
    ASSERT(suspension_activate(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_READY_ACTIVE);
    ASSERT(cpu_owner(&table) == NULL);
}

static void test_t5_cpu_rule(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(create_ready(&table, 1) == OPERATION_OK);
    ASSERT(create_ready(&table, 2) == OPERATION_OK);
    ASSERT(cpu_dispatch(&table, 1) == OPERATION_OK);
    before = table;
    ASSERT(cpu_dispatch(&table, 2) == OPERATION_CPU_BUSY);
    ASSERT(tables_equal(&table, &before));
    ASSERT(process_table_find(&table, 1)->state == STATE_RUNNING);
    ASSERT(process_table_find(&table, 2)->state == STATE_READY_ACTIVE);
    ASSERT(cpu_owner(&table) == process_table_find(&table, 1));
}

static void test_t6_invalid_operation(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 1) == OPERATION_OK);
    ASSERT(create_running(&table, 2) == OPERATION_OK);
    ASSERT(cpu_terminate(&table, 2) == OPERATION_OK);
    before = table;
    ASSERT(cpu_dispatch(&table, 1) == OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(cpu_dispatch(&table, 2) == OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(process_table_find(&table, 1)->state == STATE_NEW);
    ASSERT(process_table_find(&table, 2)->state == STATE_TERMINATED);
    ASSERT(cpu_owner(&table) == NULL);
}

static void test_suspended_admission_and_activation(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(create_admitted(&table, 7, STATE_READY_SUSPENDED) == OPERATION_OK);
    ASSERT(process_table_find(&table, 7)->state == STATE_READY_SUSPENDED);
    before = table;
    ASSERT(cpu_dispatch(&table, 7) == OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(suspension_activate(&table, 7) == OPERATION_OK);
    ASSERT(process_table_find(&table, 7)->state == STATE_READY_ACTIVE);
    ASSERT(cpu_owner(&table) == NULL);
}

static void test_running_suspend_releases_cpu(void)
{
    ProcessTable table;

    process_table_init(&table);
    ASSERT(create_running(&table, 1) == OPERATION_OK);
    ASSERT(create_ready(&table, 2) == OPERATION_OK);
    ASSERT(suspension_suspend(&table, 1) == OPERATION_OK);
    ASSERT(process_table_find(&table, 1)->state == STATE_READY_SUSPENDED);
    ASSERT(cpu_owner(&table) == NULL);
    ASSERT(cpu_dispatch(&table, 2) == OPERATION_OK);
    ASSERT(cpu_owner(&table) == process_table_find(&table, 2));
}

static void test_nonexistent_operations_preserve_table(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(create_running(&table, 1) == OPERATION_OK);
    before = table;
    ASSERT(process_table_admit(&table, 999, STATE_READY_ACTIVE) ==
           OPERATION_NOT_FOUND);
    ASSERT(process_table_admit(&table, 999, STATE_READY_SUSPENDED) ==
           OPERATION_NOT_FOUND);
    ASSERT(cpu_dispatch(&table, 999) == OPERATION_NOT_FOUND);
    ASSERT(cpu_request_io(&table, 999) == OPERATION_NOT_FOUND);
    ASSERT(cpu_terminate(&table, 999) == OPERATION_NOT_FOUND);
    ASSERT(suspension_suspend(&table, 999) == OPERATION_NOT_FOUND);
    ASSERT(suspension_activate(&table, 999) == OPERATION_NOT_FOUND);
    ASSERT(suspension_complete_io(&table, 999) == OPERATION_NOT_FOUND);
    ASSERT(tables_equal(&table, &before));
    ASSERT(cpu_owner(&table) == process_table_find(&table, 1));
}

static void test_terminated_is_final(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(create_running(&table, 1) == OPERATION_OK);
    ASSERT(cpu_terminate(&table, 1) == OPERATION_OK);
    before = table;
    ASSERT(process_table_admit(&table, 1, STATE_READY_ACTIVE) ==
           OPERATION_INVALID_TRANSITION);
    ASSERT(process_table_admit(&table, 1, STATE_READY_SUSPENDED) ==
           OPERATION_INVALID_TRANSITION);
    ASSERT(cpu_dispatch(&table, 1) == OPERATION_INVALID_TRANSITION);
    ASSERT(cpu_request_io(&table, 1) == OPERATION_INVALID_TRANSITION);
    ASSERT(cpu_terminate(&table, 1) == OPERATION_INVALID_TRANSITION);
    ASSERT(suspension_suspend(&table, 1) == OPERATION_INVALID_TRANSITION);
    ASSERT(suspension_activate(&table, 1) == OPERATION_INVALID_TRANSITION);
    ASSERT(suspension_complete_io(&table, 1) == OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(cpu_owner(&table) == NULL);
}

static void test_cpu_release_allows_next_dispatch(void)
{
    static OperationResult (*const leave_running[])(ProcessTable *, int) = {
        cpu_request_io,
        suspension_suspend,
        cpu_terminate
    };
    size_t i;

    for (i = 0; i < sizeof leave_running / sizeof leave_running[0]; ++i) {
        ProcessTable table;

        process_table_init(&table);
        ASSERT(create_running(&table, 1) == OPERATION_OK);
        ASSERT(create_ready(&table, 2) == OPERATION_OK);
        ASSERT(leave_running[i](&table, 1) == OPERATION_OK);
        ASSERT(cpu_owner(&table) == NULL);
        ASSERT(cpu_dispatch(&table, 2) == OPERATION_OK);
        ASSERT(process_table_find(&table, 2)->state == STATE_RUNNING);
        ASSERT(cpu_owner(&table) == process_table_find(&table, 2));
    }
}

static void test_every_invalid_source_preserves_state(void)
{
    static const ProcessState states[] = {
        STATE_NEW,
        STATE_READY_ACTIVE,
        STATE_READY_SUSPENDED,
        STATE_RUNNING,
        STATE_BLOCKED_ACTIVE,
        STATE_BLOCKED_SUSPENDED,
        STATE_TERMINATED
    };
    size_t i;

    for (i = 0; i < sizeof states / sizeof states[0]; ++i) {
        ProcessState source = states[i];

        if (source != STATE_NEW) {
            ProcessTable table;
            ProcessTable before;
            const Process *owner_before;

            ASSERT(prepare_state(&table, source) == OPERATION_OK);
            before = table;
            owner_before = cpu_owner(&table);
            ASSERT(process_table_admit(&table, 1, STATE_READY_ACTIVE) ==
                   OPERATION_INVALID_TRANSITION);
            ASSERT(tables_equal(&table, &before));
            ASSERT(process_table_admit(&table, 1, STATE_READY_SUSPENDED) ==
                   OPERATION_INVALID_TRANSITION);
            ASSERT(tables_equal(&table, &before));
            ASSERT(cpu_owner(&table) == owner_before);
        }
        if (source != STATE_READY_ACTIVE) {
            check_invalid_operation(cpu_dispatch, source);
        }
        if (source != STATE_RUNNING) {
            check_invalid_operation(cpu_request_io, source);
            check_invalid_operation(cpu_terminate, source);
        }
        if (source != STATE_BLOCKED_ACTIVE &&
            source != STATE_BLOCKED_SUSPENDED) {
            check_invalid_operation(suspension_complete_io, source);
        }
        if (source != STATE_READY_ACTIVE && source != STATE_RUNNING &&
            source != STATE_BLOCKED_ACTIVE) {
            check_invalid_operation(suspension_suspend, source);
        }
        if (source != STATE_READY_SUSPENDED &&
            source != STATE_BLOCKED_SUSPENDED) {
            check_invalid_operation(suspension_activate, source);
        }
    }
}

static void run_test(void (*test)(void), const char *name)
{
    int failures_before = failed_tests;

    test();
    ++tests_run;
    if (failed_tests == failures_before) {
        printf("ok %d - %s\n", tests_run, name);
    } else {
        printf("not ok %d - %s\n", tests_run, name);
    }
}

#define RUN(test) run_test(test, #test)

int main(void)
{
    RUN(test_t1_normal_path);
    RUN(test_t2_io_path);
    RUN(test_t3_suspend_and_activate);
    RUN(test_t4_suspended_blocked);
    RUN(test_t5_cpu_rule);
    RUN(test_t6_invalid_operation);
    RUN(test_suspended_admission_and_activation);
    RUN(test_running_suspend_releases_cpu);
    RUN(test_nonexistent_operations_preserve_table);
    RUN(test_terminated_is_final);
    RUN(test_cpu_release_allows_next_dispatch);
    RUN(test_every_invalid_source_preserves_state);

    printf("integration: %d tests, %d assertions, %d failures\n",
           tests_run, assertions_run, failed_tests);
    return failed_tests == 0 ? 0 : 1;
}
