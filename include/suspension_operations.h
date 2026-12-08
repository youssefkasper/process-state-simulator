#ifndef SUSPENSION_OPERATIONS_H
#define SUSPENSION_OPERATIONS_H

#include "process.h"

OperationResult suspension_suspend(ProcessTable *table, int pid);
OperationResult suspension_activate(ProcessTable *table, int pid);
OperationResult suspension_complete_io(ProcessTable *table, int pid);

#endif
