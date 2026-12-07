#ifndef SC_BASE_SRCMAP_H
#define SC_BASE_SRCMAP_H

#include "base.h"

typedef uint32_t FileId;
typedef struct { FileId file; uint32_t off; } Pos;        /* byte offset */
typedef struct { uint32_t line, col; } LineCol;
typedef struct SrcMap SrcMap;

SrcMap *srcmap_new(void);
FileId srcmap_add(SrcMap *m, const char *path, const char *text, size_t len); /* copies both */
const char *srcmap_path(const SrcMap *m, FileId f);
const char *srcmap_text(const SrcMap *m, FileId f, size_t *len);
LineCol srcmap_linecol(const SrcMap *m, Pos p);
void srcmap_free(SrcMap *m);

#endif
