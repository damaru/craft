#ifndef SC_DRIVER_PATHS_H
#define SC_DRIVER_PATHS_H

#include "base.h"

typedef struct { char *root, *target_dir, *std_dir, *prelude_dir, *rt_include, *rt_lib; } Paths;

bool paths_find(const char *argv0, Paths *out);                          /* $SAFEC_HOME, exe-relative, dev tree */
void paths_free(Paths *p);
char *paths_rt_archive(const Paths *p, const char *group, const char *name);   /* NULL if not built */

#endif
