#ifndef SC_DRIVER_CMD_SEMA_H
#define SC_DRIVER_CMD_SEMA_H

#include "session.h"

int cmd_check(Session *s);
int cmd_compile(Session *s);
int cmd_build(Session *s);

#endif
