#include "internal.h"

int sc_sig_watch(unsigned set, int *id)
{
    return sc_sig_tab_add(set, id);
}
