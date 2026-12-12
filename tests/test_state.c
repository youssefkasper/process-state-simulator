#include "state.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    static const char *const names[] = {
        "NEW", "READY_ACTIVE", "READY_SUSPENDED", "RUNNING",
        "BLOCKED_ACTIVE", "BLOCKED_SUSPENDED", "TERMINATED"
    };
    static const unsigned short legal[7] = {
        0x06, 0x0c, 0x02, 0x54, 0x22, 0x14, 0x00
    };
    int failures = 0;
    int i, j;

    for (i = 0; i < 7; ++i) {
        if (strcmp(state_name((ProcessState)i), names[i]) != 0) ++failures;
        for (j = 0; j < 7; ++j) {
            if (state_transition_is_legal((ProcessState)i, (ProcessState)j) !=
                ((legal[i] & (1u << j)) != 0)) ++failures;
        }
    }
    if (state_name((ProcessState)99)[0] != 'U') ++failures;
    printf("state: %d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
