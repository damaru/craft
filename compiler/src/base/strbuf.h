#ifndef SC_BASE_STRBUF_H
#define SC_BASE_STRBUF_H

#include "base.h"

/* Growable string builder; a zero-initialised Sb is empty and valid. */
typedef struct {
    char *p;
    size_t n, cap;
} Sb;

void sb_init(Sb *b);
void sb_putc(Sb *b, char c);
void sb_puts(Sb *b, const char *s);
void sb_putn(Sb *b, const char *s, size_t n);
void sb_printf(Sb *b, const char *fmt, ...);
const char *sb_str(Sb *b);        /* NUL-terminated, valid until the next write */
size_t sb_len(const Sb *b);
void sb_clear(Sb *b);
void sb_free(Sb *b);

#endif
