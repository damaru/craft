#include "craft_trap.h"

int main(void) {
    sc_trap("hook.craft", 1, 1, SC_TRAP_UNREACHABLE);
    return 0;
}
