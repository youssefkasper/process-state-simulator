#include "cpu_operations.h"

#include "process_table.h"

OperationResult cpu_dispatch(ProcessTable *table, int pid)
{
    return process_table_transition(table, pid, STATE_RUNNING);
}

OperationResult cpu_request_io(ProcessTable *table, int pid)
{
    const Process *process = process_table_find(table, pid);

    if (process == NULL) {
        return OPERATION_NOT_FOUND;
    }
    if (process->state != STATE_RUNNING) {
        return OPERATION_INVALID_TRANSITION;
    }
    return process_table_transition(table, pid, STATE_BLOCKED_ACTIVE);
}

OperationResult cpu_terminate(ProcessTable *table, int pid)
{
    return process_table_transition(table, pid, STATE_TERMINATED);
}

const Process *cpu_owner(const ProcessTable *table)
{
    size_t i;

    for (i = 0; i < table->count; ++i) {
        if (table->processes[i].state == STATE_RUNNING) {
            return &table->processes[i];
        }
    }
    return NULL;
}
