#include "cli.h"
#include "process_table.h"

int main(void)
{
    ProcessTable table;

    process_table_init(&table);
    cli_run(&table);
    return 0;
}
