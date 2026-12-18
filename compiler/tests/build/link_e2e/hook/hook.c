#include "safec_trap.h"

int main(void) {
    sc_trap("hook.sc", 1, 1, SC_TRAP_UNREACHABLE);
    return 0;
}
