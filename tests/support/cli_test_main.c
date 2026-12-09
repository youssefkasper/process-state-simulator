#include "cli.h"
#include "process_table.h"
#include "state_test_double.h"

int main(void)
{
    ProcessTable table;

    process_table_init(&table);
    state_test_double_reset();
    state_test_double_set_legal(true);
    cli_run(&table);
    return 0;
}
