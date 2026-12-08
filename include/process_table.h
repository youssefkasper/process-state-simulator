#ifndef PROCESS_TABLE_H
#define PROCESS_TABLE_H

#include "process.h"

void process_table_init(ProcessTable *table);
OperationResult process_table_create(ProcessTable *table, int pid);
OperationResult process_table_admit(ProcessTable *table, int pid,
                                    ProcessState destination);
const Process *process_table_find(const ProcessTable *table, int pid);
OperationResult process_table_transition(ProcessTable *table, int pid,
                                         ProcessState destination);

#endif
