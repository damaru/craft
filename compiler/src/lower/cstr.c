#include "lower/cconst.h"

#include <string.h>

static bool ascii_print(uint8_t c) {
    return c >= 0x20 && c <= 0x7e;
}

static bool hex_digit(uint8_t c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

/* Returns a C string literal including the quotes.  Printable bytes are
   copied, quote and backslash escaped, everything else as \xHH.  A C hex
   escape takes as many hex digits as follow it, so when the next byte is a
   hex digit the literal is closed and reopened: "\x01" "2".  '?' is escaped
   so no trigraph can form.  The literal's own trailing NUL is not included;
   array initialisation appends it. */
const char *cstr_bytes(Cw *w, const uint8_t *p, size_t n) {
    char *o = arena_alloc(cw_arena(w), n * 8 + 3);
    size_t k = 0;

    o[k++] = '"';
    for (size_t i = 0; i < n; i++) {
        uint8_t c = p[i];

        if (c == '"' || c == '\\') {
            o[k++] = '\\';
            o[k++] = (char)c;
        } else if (c == '?') {
            o[k++] = '\\';
            o[k++] = '?';
        } else if (ascii_print(c)) {
            o[k++] = (char)c;
        } else {
            static const char hx[] = "0123456789abcdef";

            o[k++] = '\\';
            o[k++] = 'x';
            o[k++] = hx[c >> 4];
            o[k++] = hx[c & 15];
            if (i + 1 < n && hex_digit(p[i + 1])) {
                o[k++] = '"';
                o[k++] = ' ';
                o[k++] = '"';
            }
        }
    }
    o[k++] = '"';
    o[k] = '\0';
    return o;
}
