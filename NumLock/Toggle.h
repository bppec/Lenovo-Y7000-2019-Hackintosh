#pragma once
struct Toggle {
    bool on = true, held = false;
    unsigned presses = 0;
    // One rising edge per press. On a long sampling gap restore the last choice.
    bool sample(bool pressed, bool gap) {
        bool rising = pressed && !held;
        held = pressed;
        if (gap) return true;
        if (!rising) return false;
        on = !on;
        ++presses;
        return true;
    }
};
