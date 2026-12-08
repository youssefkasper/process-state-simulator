#ifndef STATE_TEST_DOUBLE_H
#define STATE_TEST_DOUBLE_H

#include "state.h"

void state_test_double_reset(void);
void state_test_double_set_legal(bool legal);
size_t state_test_double_call_count(void);
ProcessState state_test_double_last_source(void);
ProcessState state_test_double_last_destination(void);

#endif
