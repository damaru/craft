#include "internal.h"

void sc_sig_unwatch(int id)
{
    sc_sig_tab_remove(id);
}
