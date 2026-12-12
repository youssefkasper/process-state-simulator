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

static void test_initialization(void)
{
    ProcessTable table;
    size_t i;

    process_table_init(&table);
    ASSERT(table.count == 0);
    for (i = 0; i < PROCESS_TABLE_CAPACITY; ++i) {
        ASSERT(table.processes[i].pid == 0);
        ASSERT(table.processes[i].state == STATE_NEW);
    }
    ASSERT(state_test_double_call_count() == 0);
}

static void test_creation_in_new(void)
{
    ProcessTable table;
    const Process *process;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 42) == OPERATION_OK);
    ASSERT(table.count == 1);
    process = process_table_find(&table, 42);
    ASSERT(process != NULL);
    ASSERT(process->pid == 42);
    ASSERT(process->state == STATE_NEW);
    ASSERT(state_test_double_call_count() == 0);
}

static void test_pid_search(void)
{
    ProcessTable table;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 10) == OPERATION_OK);
    ASSERT(process_table_create(&table, 20) == OPERATION_OK);
    ASSERT(process_table_find(&table, 10) == &table.processes[0]);
    ASSERT(process_table_find(&table, 20) == &table.processes[1]);
    ASSERT(process_table_find(&table, 99) == NULL);
    ASSERT(table.count == 2);
}

static void test_duplicate_rejection_preserves_table(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 7) == OPERATION_OK);
    before = table;
    ASSERT(process_table_create(&table, 7) == OPERATION_DUPLICATE_PID);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 0);
}

static void test_capacity_and_overflow_preserve_table(void)
{
    ProcessTable table;
    ProcessTable before;
    size_t i;

    process_table_init(&table);
    for (i = 0; i < PROCESS_TABLE_CAPACITY; ++i) {
        ASSERT(process_table_create(&table, 100 + (int)i) == OPERATION_OK);
        ASSERT(table.count == i + 1);
        ASSERT(table.processes[i].pid == 100 + (int)i);
        ASSERT(table.processes[i].state == STATE_NEW);
    }
    ASSERT(table.count == PROCESS_TABLE_CAPACITY);
    before = table;
    ASSERT(process_table_create(&table, 999) == OPERATION_TABLE_FULL);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 0);
}

static void test_admit_active_calls_validator(void)
{
    ProcessTable table;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 1) == OPERATION_OK);
    state_test_double_set_legal(true);
    ASSERT(process_table_admit(&table, 1, STATE_READY_ACTIVE) == OPERATION_OK);
    ASSERT(table.processes[0].state == STATE_READY_ACTIVE);
    ASSERT(table.count == 1);
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_NEW);
    ASSERT(state_test_double_last_destination() == STATE_READY_ACTIVE);
}

static void test_admit_suspended_calls_validator(void)
{
    ProcessTable table;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 2) == OPERATION_OK);
    state_test_double_set_legal(true);
    ASSERT(process_table_admit(&table, 2, STATE_READY_SUSPENDED) ==
           OPERATION_OK);
    ASSERT(table.processes[0].state == STATE_READY_SUSPENDED);
    ASSERT(table.count == 1);
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_NEW);
    ASSERT(state_test_double_last_destination() == STATE_READY_SUSPENDED);
}

static void test_invalid_admission_destinations_preserve_table(void)
{
    static const ProcessState invalid_destinations[] = {
        STATE_NEW,
        STATE_RUNNING,
        STATE_BLOCKED_ACTIVE,
        STATE_BLOCKED_SUSPENDED,
        STATE_TERMINATED
    };
    ProcessTable table;
    ProcessTable before;
    size_t i;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 3) == OPERATION_OK);
    before = table;
    state_test_double_set_legal(true);
    for (i = 0; i < sizeof invalid_destinations / sizeof invalid_destinations[0];
         ++i) {
        ASSERT(process_table_admit(&table, 3, invalid_destinations[i]) ==
               OPERATION_INVALID_TRANSITION);
        ASSERT(tables_equal(&table, &before));
    }
    ASSERT(state_test_double_call_count() == 0);
}

static void test_rejected_admission_preserves_table(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 4) == OPERATION_OK);
    before = table;
    state_test_double_set_legal(false);
    ASSERT(process_table_admit(&table, 4, STATE_READY_ACTIVE) ==
           OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_NEW);
    ASSERT(state_test_double_last_destination() == STATE_READY_ACTIVE);
}

static void test_admission_from_non_new_preserves_table(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 9) == OPERATION_OK);
    state_test_double_set_legal(true);
    ASSERT(process_table_transition(&table, 9, STATE_RUNNING) == OPERATION_OK);
    before = table;
    state_test_double_reset();
    state_test_double_set_legal(true);
    ASSERT(process_table_admit(&table, 9, STATE_READY_SUSPENDED) ==
           OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 0);
}

static void test_nonexistent_admission_preserves_table(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 5) == OPERATION_OK);
    before = table;
    state_test_double_set_legal(true);
    ASSERT(process_table_admit(&table, 99, STATE_READY_ACTIVE) ==
           OPERATION_NOT_FOUND);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 0);
}

static void test_accepted_transition_uses_validator(void)
{
    ProcessTable table;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 6) == OPERATION_OK);
    state_test_double_set_legal(true);
    ASSERT(process_table_transition(&table, 6, STATE_READY_ACTIVE) ==
           OPERATION_OK);
    ASSERT(table.processes[0].state == STATE_READY_ACTIVE);
    ASSERT(table.count == 1);
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_NEW);
    ASSERT(state_test_double_last_destination() == STATE_READY_ACTIVE);
}

static void test_rejected_transition_preserves_complete_table(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 1) == OPERATION_OK);
    ASSERT(process_table_create(&table, 2) == OPERATION_OK);
    state_test_double_set_legal(true);
    ASSERT(process_table_admit(&table, 1, STATE_READY_ACTIVE) == OPERATION_OK);
    before = table;
    state_test_double_reset();
    state_test_double_set_legal(false);
    ASSERT(process_table_transition(&table, 1, STATE_RUNNING) ==
           OPERATION_INVALID_TRANSITION);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 1);
    ASSERT(state_test_double_last_source() == STATE_READY_ACTIVE);
    ASSERT(state_test_double_last_destination() == STATE_RUNNING);
}

static void test_nonexistent_transition_preserves_table(void)
{
    ProcessTable table;
    ProcessTable before;

    process_table_init(&table);
    ASSERT(process_table_create(&table, 8) == OPERATION_OK);
    before = table;
    state_test_double_set_legal(true);
    ASSERT(process_table_transition(&table, 404, STATE_READY_ACTIVE) ==
           OPERATION_NOT_FOUND);
    ASSERT(tables_equal(&table, &before));
    ASSERT(state_test_double_call_count() == 0);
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
    RUN(test_initialization);
    RUN(test_creation_in_new);
    RUN(test_pid_search);
    RUN(test_duplicate_rejection_preserves_table);
    RUN(test_capacity_and_overflow_preserve_table);
    RUN(test_admit_active_calls_validator);
    RUN(test_admit_suspended_calls_validator);
    RUN(test_invalid_admission_destinations_preserve_table);
    RUN(test_rejected_admission_preserves_table);
    RUN(test_admission_from_non_new_preserves_table);
    RUN(test_nonexistent_admission_preserves_table);
    RUN(test_accepted_transition_uses_validator);
    RUN(test_rejected_transition_preserves_complete_table);
    RUN(test_nonexistent_transition_preserves_table);

    printf("process-table: %d tests, %d assertions, %d failures\n",
           tests_run, assertions_run, failed_tests);
    return failed_tests == 0 ? 0 : 1;
}
