#ifndef SC_BASE_MAP_H
#define SC_BASE_MAP_H

#include "base.h"

typedef struct Map Map;
typedef uint64_t (*MapHash)(const void *key);
typedef bool (*MapEq)(const void *a, const void *b);

Map *map_new(MapHash h, MapEq eq);
Map *map_new_ptr(void);                       /* keys compared as pointer values */
Map *map_new_str(void);                       /* keys are NUL-terminated strings; not copied */
#define MAP_KEY(n) ((const void *)(uintptr_t)(n))   /* integer and Sym keys */

void *map_get(const Map *m, const void *key);       /* NULL if absent */
bool map_has(const Map *m, const void *key);
void map_put(Map *m, const void *key, void *val);   /* insert, or replace keeping position */
bool map_del(Map *m, const void *key);
size_t map_count(const Map *m);
bool map_next(const Map *m, size_t *it, const void **key, void **val);  /* *it starts at 0; insertion order */
void map_free(Map *m);                               /* does not free keys or values */

#endif
