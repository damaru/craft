#ifndef SC_SEMA_FSUTIL_H
#define SC_SEMA_FSUTIL_H

#include "base.h"

char  *fs_read_all(const char *path, size_t *len);
char  *fs_realpath(const char *path);
char  *fs_join(const char *a, const char *b);
char  *fs_dirname(const char *path);
bool   fs_is_regular(const char *path);
long long fs_size(const char *path);
long long fs_mtime(const char *path);
int    fs_mkdirs(const char *path);
bool   fs_exists(const char *path);
void   fs_sha256_hex(const void *p, size_t n, char out[65]);

/* Process-local byte cache for `.crafti` files (opt-in from CLI main). */
void   fs_cache_enable(bool on);
void   fs_cache_put(const char *path, const char *buf, size_t len);
void   fs_cache_invalidate(const char *path);
void   fs_cache_clear(void);

#endif
