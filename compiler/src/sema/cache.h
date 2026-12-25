#ifndef SC_SEMA_CACHE_H
#define SC_SEMA_CACHE_H

#include "sema/sema.h"
#include "modules.h"

/* Content-addressed interface cache helpers. */
char *iface_cache_key(Sema *s, const Module *m);
char *iface_cache_path(Sema *s, const Module *m);
void  iface_cache_cleanup(Sema *s);

#endif
