#include "state.h"

const char *state_name(ProcessState state)
{
    switch (state) {
    case STATE_NEW: return "NEW";
    case STATE_READY_ACTIVE: return "READY_ACTIVE";
    case STATE_READY_SUSPENDED: return "READY_SUSPENDED";
    case STATE_RUNNING: return "RUNNING";
    case STATE_BLOCKED_ACTIVE: return "BLOCKED_ACTIVE";
    case STATE_BLOCKED_SUSPENDED: return "BLOCKED_SUSPENDED";
    case STATE_TERMINATED: return "TERMINATED";
    default: return "UNKNOWN";
    }
}

bool state_transition_is_legal(ProcessState source, ProcessState destination)
{
    switch (source) {
    case STATE_NEW:
        return destination == STATE_READY_ACTIVE ||
               destination == STATE_READY_SUSPENDED;
    case STATE_READY_ACTIVE:
        return destination == STATE_RUNNING ||
               destination == STATE_READY_SUSPENDED;
    case STATE_RUNNING:
        return destination == STATE_BLOCKED_ACTIVE ||
               destination == STATE_READY_SUSPENDED ||
               destination == STATE_TERMINATED;
    case STATE_BLOCKED_ACTIVE:
        return destination == STATE_READY_ACTIVE ||
               destination == STATE_BLOCKED_SUSPENDED;
    case STATE_READY_SUSPENDED:
        return destination == STATE_READY_ACTIVE;
    case STATE_BLOCKED_SUSPENDED:
        return destination == STATE_BLOCKED_ACTIVE ||
               destination == STATE_READY_SUSPENDED;
    case STATE_TERMINATED:
    default:
        return false;
    }
}
