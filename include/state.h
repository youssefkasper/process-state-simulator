#ifndef STATE_H
#define STATE_H

#include <stdbool.h>

#include "process.h"

const char *state_name(ProcessState state);
bool state_transition_is_legal(ProcessState source,
                               ProcessState destination);

#endif
