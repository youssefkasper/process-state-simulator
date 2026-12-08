#include "state_test_double.h"

static bool legal;
static size_t call_count;
static ProcessState last_source;
static ProcessState last_destination;

void state_test_double_reset(void)
{
    legal = false;
    call_count = 0;
    last_source = STATE_NEW;
    last_destination = STATE_NEW;
}

void state_test_double_set_legal(bool value)
{
    legal = value;
}

size_t state_test_double_call_count(void)
{
    return call_count;
}

ProcessState state_test_double_last_source(void)
{
    return last_source;
}

ProcessState state_test_double_last_destination(void)
{
    return last_destination;
}

bool state_transition_is_legal(ProcessState source, ProcessState destination)
{
    ++call_count;
    last_source = source;
    last_destination = destination;
    return legal;
}
