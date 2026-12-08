#ifndef CPU_OPERATIONS_H
#define CPU_OPERATIONS_H

#include "process.h"

OperationResult cpu_dispatch(ProcessTable *table, int pid);
OperationResult cpu_request_io(ProcessTable *table, int pid);
OperationResult cpu_terminate(ProcessTable *table, int pid);
const Process *cpu_owner(const ProcessTable *table);

#endif
