#include "suspension_operations.h"

#include "process_table.h"

OperationResult suspension_suspend(ProcessTable *table, int pid)
{
    const Process *process = process_table_find(table, pid);
    ProcessState destination;

    if (process == NULL) {
        return OPERATION_NOT_FOUND;
    }

    switch (process->state) {
    case STATE_READY_ACTIVE:
    case STATE_RUNNING:
        destination = STATE_READY_SUSPENDED;
        break;
    case STATE_BLOCKED_ACTIVE:
        destination = STATE_BLOCKED_SUSPENDED;
        break;
    default:
        return OPERATION_INVALID_TRANSITION;
    }
    return process_table_transition(table, pid, destination);
}

OperationResult suspension_activate(ProcessTable *table, int pid)
{
    const Process *process = process_table_find(table, pid);
    ProcessState destination;

    if (process == NULL) {
        return OPERATION_NOT_FOUND;
    }

    switch (process->state) {
    case STATE_READY_SUSPENDED:
        destination = STATE_READY_ACTIVE;
        break;
    case STATE_BLOCKED_SUSPENDED:
        destination = STATE_BLOCKED_ACTIVE;
        break;
    default:
        return OPERATION_INVALID_TRANSITION;
    }
    return process_table_transition(table, pid, destination);
}

OperationResult suspension_complete_io(ProcessTable *table, int pid)
{
    const Process *process = process_table_find(table, pid);
    ProcessState destination;

    if (process == NULL) {
        return OPERATION_NOT_FOUND;
    }

    switch (process->state) {
    case STATE_BLOCKED_ACTIVE:
        destination = STATE_READY_ACTIVE;
        break;
    case STATE_BLOCKED_SUSPENDED:
        destination = STATE_READY_SUSPENDED;
        break;
    default:
        return OPERATION_INVALID_TRANSITION;
    }
    return process_table_transition(table, pid, destination);
}
