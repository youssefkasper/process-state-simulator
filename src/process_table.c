#include "process_table.h"

#include "state.h"

static Process *find_mutable(ProcessTable *table, int pid)
{
    size_t i;

    for (i = 0; i < table->count; ++i) {
        if (table->processes[i].pid == pid) {
            return &table->processes[i];
        }
    }
    return NULL;
}

void process_table_init(ProcessTable *table)
{
    size_t i;

    table->count = 0;
    for (i = 0; i < PROCESS_TABLE_CAPACITY; ++i) {
        table->processes[i].pid = 0;
        table->processes[i].state = STATE_NEW;
    }
}

OperationResult process_table_create(ProcessTable *table, int pid)
{
    if (find_mutable(table, pid) != NULL) {
        return OPERATION_DUPLICATE_PID;
    }
    if (table->count == PROCESS_TABLE_CAPACITY) {
        return OPERATION_TABLE_FULL;
    }

    table->processes[table->count].pid = pid;
    table->processes[table->count].state = STATE_NEW;
    ++table->count;
    return OPERATION_OK;
}

OperationResult process_table_admit(ProcessTable *table, int pid,
                                    ProcessState destination)
{
    const Process *process;

    if (destination != STATE_READY_ACTIVE &&
        destination != STATE_READY_SUSPENDED) {
        return OPERATION_INVALID_TRANSITION;
    }
    process = process_table_find(table, pid);
    if (process == NULL) {
        return OPERATION_NOT_FOUND;
    }
    if (process->state != STATE_NEW) {
        return OPERATION_INVALID_TRANSITION;
    }
    return process_table_transition(table, pid, destination);
}

const Process *process_table_find(const ProcessTable *table, int pid)
{
    size_t i;

    for (i = 0; i < table->count; ++i) {
        if (table->processes[i].pid == pid) {
            return &table->processes[i];
        }
    }
    return NULL;
}

OperationResult process_table_transition(ProcessTable *table, int pid,
                                         ProcessState destination)
{
    Process *process = find_mutable(table, pid);
    size_t i;

    if (process == NULL) {
        return OPERATION_NOT_FOUND;
    }
    if (!state_transition_is_legal(process->state, destination)) {
        return OPERATION_INVALID_TRANSITION;
    }

    if (destination == STATE_RUNNING) {
        for (i = 0; i < table->count; ++i) {
            if (&table->processes[i] != process &&
                table->processes[i].state == STATE_RUNNING) {
                return OPERATION_CPU_BUSY;
            }
        }
    }

    process->state = destination;
    return OPERATION_OK;
}
