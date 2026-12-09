#include "cli.h"

#include "cpu_operations.h"
#include "process_table.h"
#include "state.h"
#include "suspension_operations.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_LINE_SIZE 128

typedef OperationResult (*PidOperation)(ProcessTable *table, int pid);

enum ReadResult {
    READ_INVALID = -1,
    READ_EOF = 0,
    READ_VALID = 1
};

static int read_complete_line(char line[INPUT_LINE_SIZE])
{
    int ch;

    if (fgets(line, INPUT_LINE_SIZE, stdin) == NULL) {
        return 0;
    }
    if (strchr(line, '\n') == NULL && !feof(stdin)) {
        do {
            ch = getchar();
        } while (ch != '\n' && ch != EOF);
        return 2;
    }
    return 1;
}

static int parse_int(const char *text, int *value)
{
    char *end;
    long parsed;

    while (isspace((unsigned char)*text)) {
        ++text;
    }
    if (*text == '\0') {
        return 0;
    }

    errno = 0;
    parsed = strtol(text, &end, 10);
    if (end == text || errno == ERANGE || parsed < INT_MIN ||
        parsed > INT_MAX) {
        return 0;
    }
    while (isspace((unsigned char)*end)) {
        ++end;
    }
    if (*end != '\0') {
        return 0;
    }

    *value = (int)parsed;
    return 1;
}

static int read_int_prompt(const char *prompt, int *value)
{
    char line[INPUT_LINE_SIZE];
    int status;

    printf("%s", prompt);
    fflush(stdout);
    status = read_complete_line(line);
    if (status == 0) {
        printf("\nEnd of input. Exiting.\n");
        return READ_EOF;
    }
    if (status == 2) {
        printf("Input is too long. Please try again.\n");
        return READ_INVALID;
    }
    if (!parse_int(line, value)) {
        printf("Invalid numeric input. Please try again.\n");
        return READ_INVALID;
    }
    return READ_VALID;
}

static void print_menu(void)
{
    printf("\nProcess State Transition Simulator\n");
    printf("1. Create process\n");
    printf("2. Admit process\n");
    printf("3. Dispatch process\n");
    printf("4. Request I/O\n");
    printf("5. Complete I/O event\n");
    printf("6. Suspend process\n");
    printf("7. Activate process\n");
    printf("8. Terminate process\n");
    printf("9. List processes\n");
    printf("0. Exit\n");
}

static void report_result(const ProcessTable *table, int pid,
                          bool had_previous, ProcessState previous_state,
                          OperationResult result)
{
    const Process *current = process_table_find(table, pid);

    switch (result) {
    case OPERATION_OK:
        if (current == NULL) {
            printf("Accepted: operation for PID %d.\n", pid);
        } else if (had_previous) {
            printf("Accepted: PID %d: %s -> %s\n", pid,
                   state_name(previous_state), state_name(current->state));
        } else {
            printf("Created process %d in state %s.\n", pid,
                   state_name(current->state));
        }
        break;
    case OPERATION_DUPLICATE_PID:
        printf("Rejected: PID %d already exists.\n", pid);
        break;
    case OPERATION_NOT_FOUND:
        printf("Rejected: PID %d does not exist.\n", pid);
        break;
    case OPERATION_TABLE_FULL:
        printf("Rejected: process table is full (maximum 20 processes).\n");
        break;
    case OPERATION_INVALID_TRANSITION:
        printf("Rejected: transition is not allowed for PID %d.\n", pid);
        break;
    case OPERATION_CPU_BUSY:
        printf("Rejected: CPU is busy; PID %d was not dispatched.\n", pid);
        break;
    case OPERATION_INVALID_INPUT:
        printf("Rejected: invalid input for PID %d.\n", pid);
        break;
    default:
        printf("Rejected: operation failed for PID %d.\n", pid);
        break;
    }
}

static int handle_create(ProcessTable *table)
{
    int pid;
    int status = read_int_prompt("PID: ", &pid);
    const Process *previous;
    ProcessState previous_state = STATE_NEW;
    bool had_previous;
    OperationResult result;

    if (status != READ_VALID) {
        return status == READ_EOF;
    }

    previous = process_table_find(table, pid);
    had_previous = previous != NULL;
    if (had_previous) {
        previous_state = previous->state;
    }
    result = process_table_create(table, pid);
    report_result(table, pid, had_previous, previous_state, result);
    return 0;
}

static int handle_admit(ProcessTable *table)
{
    int pid;
    int choice;
    int status = read_int_prompt("PID: ", &pid);
    const Process *previous;
    ProcessState previous_state = STATE_NEW;
    ProcessState destination;
    bool had_previous;
    OperationResult result;

    if (status != READ_VALID) {
        return status == READ_EOF;
    }

    printf("Admission destination:\n");
    printf("1. READY_ACTIVE\n");
    printf("2. READY_SUSPENDED\n");
    status = read_int_prompt("Admission choice (1 or 2): ", &choice);
    if (status != READ_VALID) {
        return status == READ_EOF;
    }
    if (choice == 1) {
        destination = STATE_READY_ACTIVE;
    } else if (choice == 2) {
        destination = STATE_READY_SUSPENDED;
    } else {
        printf("Invalid admission choice. Choose 1 or 2.\n");
        return 0;
    }

    previous = process_table_find(table, pid);
    had_previous = previous != NULL;
    if (had_previous) {
        previous_state = previous->state;
    }
    result = process_table_admit(table, pid, destination);
    report_result(table, pid, had_previous, previous_state, result);
    return 0;
}

static int handle_operation(ProcessTable *table, PidOperation operation)
{
    int pid;
    int status = read_int_prompt("PID: ", &pid);
    const Process *previous;
    ProcessState previous_state = STATE_NEW;
    bool had_previous;
    OperationResult result;

    if (status != READ_VALID) {
        return status == READ_EOF;
    }

    previous = process_table_find(table, pid);
    had_previous = previous != NULL;
    if (had_previous) {
        previous_state = previous->state;
    }
    result = operation(table, pid);
    report_result(table, pid, had_previous, previous_state, result);
    return 0;
}

static void list_processes(const ProcessTable *table)
{
    size_t i;

    if (table->count == 0) {
        printf("No processes are present.\n");
        return;
    }
    for (i = 0; i < table->count; ++i) {
        printf("PID %d: %s\n", table->processes[i].pid,
               state_name(table->processes[i].state));
    }
}

void cli_run(ProcessTable *table)
{
    int should_exit = 0;

    while (!should_exit) {
        int choice;
        int status;

        print_menu();
        status = read_int_prompt("Menu choice: ", &choice);
        if (status == READ_EOF) {
            return;
        }
        if (status == READ_INVALID) {
            continue;
        }

        switch (choice) {
        case 0:
            printf("Exiting.\n");
            return;
        case 1:
            should_exit = handle_create(table);
            break;
        case 2:
            should_exit = handle_admit(table);
            break;
        case 3:
            should_exit = handle_operation(table, cpu_dispatch);
            break;
        case 4:
            should_exit = handle_operation(table, cpu_request_io);
            break;
        case 5:
            should_exit = handle_operation(table, suspension_complete_io);
            break;
        case 6:
            should_exit = handle_operation(table, suspension_suspend);
            break;
        case 7:
            should_exit = handle_operation(table, suspension_activate);
            break;
        case 8:
            should_exit = handle_operation(table, cpu_terminate);
            break;
        case 9:
            list_processes(table);
            break;
        default:
            printf("Invalid menu choice. Choose a value from 0 to 9.\n");
            break;
        }
    }
}
