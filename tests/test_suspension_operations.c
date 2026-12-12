#include "process_table.h"
#include "state_test_double.h"
#include "suspension_operations.h"

#include <stdio.h>

static int failures;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "failed: %s\n", #x); ++failures; } } while (0)

static void setup(ProcessTable *table, ProcessState state)
{
    process_table_init(table);
    CHECK(process_table_create(table, 1) == OPERATION_OK);
    if (state != STATE_NEW) {
        state_test_double_set_legal(true);
        CHECK(process_table_transition(table, 1, state) == OPERATION_OK);
    }
    state_test_double_reset();
    state_test_double_set_legal(true);
}

static void accepted(OperationResult (*operation)(ProcessTable *, int),
                     ProcessState source, ProcessState destination)
{
    ProcessTable table;
    setup(&table, source);
    CHECK(operation(&table, 1) == OPERATION_OK);
    CHECK(table.processes[0].state == destination);
    CHECK(state_test_double_call_count() == 1);
    CHECK(state_test_double_last_source() == source);
    CHECK(state_test_double_last_destination() == destination);
}

int main(void)
{
    ProcessTable table, before;
    ProcessState states[] = { STATE_NEW, STATE_READY_ACTIVE, STATE_READY_SUSPENDED,
        STATE_RUNNING, STATE_BLOCKED_ACTIVE, STATE_BLOCKED_SUSPENDED, STATE_TERMINATED };
    size_t i;
    accepted(suspension_suspend, STATE_READY_ACTIVE, STATE_READY_SUSPENDED);
    accepted(suspension_suspend, STATE_RUNNING, STATE_READY_SUSPENDED);
    accepted(suspension_suspend, STATE_BLOCKED_ACTIVE, STATE_BLOCKED_SUSPENDED);
    accepted(suspension_activate, STATE_READY_SUSPENDED, STATE_READY_ACTIVE);
    accepted(suspension_activate, STATE_BLOCKED_SUSPENDED, STATE_BLOCKED_ACTIVE);
    accepted(suspension_complete_io, STATE_BLOCKED_ACTIVE, STATE_READY_ACTIVE);
    accepted(suspension_complete_io, STATE_BLOCKED_SUSPENDED, STATE_READY_SUSPENDED);

    setup(&table, STATE_NEW);
    before = table;
    CHECK(suspension_suspend(&table, 999) == OPERATION_NOT_FOUND);
    CHECK(suspension_activate(&table, 999) == OPERATION_NOT_FOUND);
    CHECK(suspension_complete_io(&table, 999) == OPERATION_NOT_FOUND);
    CHECK(table.count == before.count && table.processes[0].state == before.processes[0].state);
    for (i = 0; i < sizeof states / sizeof states[0]; ++i) {
        setup(&table, states[i]); before = table;
        if (states[i] != STATE_READY_ACTIVE && states[i] != STATE_RUNNING && states[i] != STATE_BLOCKED_ACTIVE)
            CHECK(suspension_suspend(&table, 1) == OPERATION_INVALID_TRANSITION);
        if (states[i] != STATE_READY_SUSPENDED && states[i] != STATE_BLOCKED_SUSPENDED)
            CHECK(suspension_activate(&table, 1) == OPERATION_INVALID_TRANSITION);
        if (states[i] != STATE_BLOCKED_ACTIVE && states[i] != STATE_BLOCKED_SUSPENDED)
            CHECK(suspension_complete_io(&table, 1) == OPERATION_INVALID_TRANSITION);
        CHECK(table.count == before.count && table.processes[0].state == before.processes[0].state);
    }
    printf("suspension operations: %d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
