#ifndef SC_DRIVER_CMD_SEMA_H
#define SC_DRIVER_CMD_SEMA_H

#include "session.h"

int cmd_check(Session *s);
int cmd_compile(Session *s);
int cmd_build(Session *s);
int cmd_link(Session *s);
int cmd_test(Session *s);
int cmd_demangle(Session *s);
int cmd_api(Session *s);
int cmd_fmt(Session *s);
int cmd_doc(Session *s);
int cmd_lsp(Session *s);
int cmd_cache(Session *s);

#endif
