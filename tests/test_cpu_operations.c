#include "cpu_operations.h"
#include "process_table.h"
#include "state_test_double.h"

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

static OperationResult create_ready(ProcessTable *table, int pid)
{
    OperationResult result = process_table_create(table, pid);

    if (result != OPERATION_OK) {
        return result;
    }
    state_test_double_set_legal(true);
    return process_table_admit(table, pid, STATE_READY_ACTIVE);
}

static OperationResult create_running(ProcessTable *table, int pid)
{
    OperationResult result = create_ready(table, pid);

    if (result != OPERATION_OK) {
        return result;
    }
    return cpu_dispatch(table, pid);
}

static void test_cpu_owner_while_idle(void)
{
    ProcessTable table;

    process_table_init(&table);
    ASSERT(cpu_owner(&table) == NULL);
    ASSERT(create_ready(&table, 1) == OPERATION_OK);
    ASSERT(cpu_owner(&table) == NULL);
}

static void test_dispatch_maps_to_running_and_sets_owner(void)
{
    ProcessTable table;
    const Process *owner;

    process_table_init(&table);
    ASSERT(create_ready(&table, 1) == OPERATION_OK);
    state_test_double_reset();
    state_test_double_set_legal(true);
    ASSERT(cpu_dispatch(&table, 1) == OPERATION_OK);
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_READY_ACTIVE);
    ASSERT(state_test_double_last_destination() == STATE_RUNNING);
    owner = cpu_owner(&table);
    ASSERT(owner != NULL);
    ASSERT(owner->pid == 1);
    ASSERT(owner->state == STATE_RUNNING);
    ASSERT(owner == process_table_find(&table, 1));
}

static void test_cpu_busy_rejection_preserves_table_and_owner(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(create_ready(&table, 1) == OPERATION_OK);
    ASSERT(create_ready(&table, 2) == OPERATION_OK);
    ASSERT(cpu_dispatch(&table, 1) == OPERATION_OK);
    before = table;
    state_test_double_reset();
    state_test_double_set_legal(true);
    ASSERT(cpu_dispatch(&table, 2) == OPERATION_CPU_BUSY);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_READY_ACTIVE);
    ASSERT(state_test_double_last_destination() == STATE_RUNNING);
    ASSERT(cpu_owner(&table) != NULL);
    ASSERT(cpu_owner(&table)->pid == 1);
    ASSERT(process_table_find(&table, 2)->state == STATE_READY_ACTIVE);
}

static void test_legality_is_checked_before_cpu_availability(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(create_ready(&table, 1) == OPERATION_OK);
    ASSERT(create_ready(&table, 2) == OPERATION_OK);
    ASSERT(cpu_dispatch(&table, 1) == OPERATION_OK);
    before = table;
    state_test_double_reset();
    state_test_double_set_legal(false);
    ASSERT(cpu_dispatch(&table, 2) == OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_READY_ACTIVE);
    ASSERT(state_test_double_last_destination() == STATE_RUNNING);
    ASSERT(cpu_owner(&table) != NULL);
    ASSERT(cpu_owner(&table)->pid == 1);
}

static void test_io_request_maps_to_blocked_and_releases_cpu(void)
{
    ProcessTable table;

    process_table_init(&table);
    ASSERT(create_running(&table, 10) == OPERATION_OK);
    state_test_double_reset();
    state_test_double_set_legal(true);
    ASSERT(cpu_request_io(&table, 10) == OPERATION_OK);
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_RUNNING);
    ASSERT(state_test_double_last_destination() == STATE_BLOCKED_ACTIVE);
    ASSERT(process_table_find(&table, 10)->state == STATE_BLOCKED_ACTIVE);
    ASSERT(cpu_owner(&table) == NULL);
}

static void test_termination_maps_to_terminated_and_releases_cpu(void)
{
    ProcessTable table;

    process_table_init(&table);
    ASSERT(create_running(&table, 11) == OPERATION_OK);
    state_test_double_reset();
    state_test_double_set_legal(true);
    ASSERT(cpu_terminate(&table, 11) == OPERATION_OK);
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_RUNNING);
    ASSERT(state_test_double_last_destination() == STATE_TERMINATED);
    ASSERT(process_table_find(&table, 11) != NULL);
    ASSERT(process_table_find(&table, 11)->state == STATE_TERMINATED);
    ASSERT(table.count == 1);
    ASSERT(cpu_owner(&table) == NULL);
}

static void test_invalid_io_preserves_running_state_and_owner(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(create_running(&table, 12) == OPERATION_OK);
    before = table;
    state_test_double_reset();
    state_test_double_set_legal(false);
    ASSERT(cpu_request_io(&table, 12) == OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_RUNNING);
    ASSERT(state_test_double_last_destination() == STATE_BLOCKED_ACTIVE);
    ASSERT(cpu_owner(&table) != NULL);
    ASSERT(cpu_owner(&table)->pid == 12);
}

static void test_io_request_from_non_running_preserves_table(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 12) == OPERATION_OK);
    state_test_double_set_legal(true);
    ASSERT(process_table_transition(&table, 12, STATE_BLOCKED_SUSPENDED) ==
           OPERATION_OK);
    before = table;
    state_test_double_reset();
    state_test_double_set_legal(true);
    ASSERT(cpu_request_io(&table, 12) == OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 0);
    ASSERT(cpu_owner(&table) == NULL);
}

static void test_invalid_termination_preserves_ready_state_and_idle_cpu(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(create_ready(&table, 13) == OPERATION_OK);
    before = table;
    state_test_double_reset();
    state_test_double_set_legal(false);
    ASSERT(cpu_terminate(&table, 13) == OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_READY_ACTIVE);
    ASSERT(state_test_double_last_destination() == STATE_TERMINATED);
    ASSERT(cpu_owner(&table) == NULL);
}

static void test_nonexistent_cpu_operations_preserve_table_and_owner(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(create_running(&table, 14) == OPERATION_OK);
    before = table;
    state_test_double_reset();
    state_test_double_set_legal(true);
    ASSERT(cpu_dispatch(&table, 404) == OPERATION_NOT_FOUND);
    ASSERT(cpu_request_io(&table, 404) == OPERATION_NOT_FOUND);
    ASSERT(cpu_terminate(&table, 404) == OPERATION_NOT_FOUND);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 0);
    ASSERT(cpu_owner(&table) != NULL);
    ASSERT(cpu_owner(&table)->pid == 14);
}

static void test_rejected_dispatch_does_not_acquire_idle_cpu(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 15) == OPERATION_OK);
    before = table;
    state_test_double_set_legal(false);
    ASSERT(cpu_dispatch(&table, 15) == OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_NEW);
    ASSERT(state_test_double_last_destination() == STATE_RUNNING);
    ASSERT(cpu_owner(&table) == NULL);
}

static void run_test(void (*test)(void), const char *name)
{
    int failures_before = failed_tests;

    state_test_double_reset();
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
    RUN(test_cpu_owner_while_idle);
    RUN(test_dispatch_maps_to_running_and_sets_owner);
    RUN(test_cpu_busy_rejection_preserves_table_and_owner);
    RUN(test_legality_is_checked_before_cpu_availability);
    RUN(test_io_request_maps_to_blocked_and_releases_cpu);
    RUN(test_termination_maps_to_terminated_and_releases_cpu);
    RUN(test_invalid_io_preserves_running_state_and_owner);
    RUN(test_io_request_from_non_running_preserves_table);
    RUN(test_invalid_termination_preserves_ready_state_and_idle_cpu);
    RUN(test_nonexistent_cpu_operations_preserve_table_and_owner);
    RUN(test_rejected_dispatch_does_not_acquire_idle_cpu);

    printf("cpu-operations: %d tests, %d assertions, %d failures\n",
           tests_run, assertions_run, failed_tests);
    return failed_tests == 0 ? 0 : 1;
}
