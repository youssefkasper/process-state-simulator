#ifndef PROCESS_H
#define PROCESS_H

#include <stddef.h>

#define PROCESS_TABLE_CAPACITY 20

typedef enum {
    STATE_NEW,
    STATE_READY_ACTIVE,
    STATE_READY_SUSPENDED,
    STATE_RUNNING,
    STATE_BLOCKED_ACTIVE,
    STATE_BLOCKED_SUSPENDED,
    STATE_TERMINATED
} ProcessState;

typedef struct {
    int pid;
    ProcessState state;
} Process;

typedef struct {
    Process processes[PROCESS_TABLE_CAPACITY];
    size_t count;
} ProcessTable;

typedef enum {
    OPERATION_OK,
    OPERATION_DUPLICATE_PID,
    OPERATION_NOT_FOUND,
    OPERATION_TABLE_FULL,
    OPERATION_INVALID_TRANSITION,
    OPERATION_CPU_BUSY,
    OPERATION_INVALID_INPUT
} OperationResult;

#endif
