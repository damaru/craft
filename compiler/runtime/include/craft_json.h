#ifndef SC_CRAFT_JSON_H
#define SC_CRAFT_JSON_H

#include <stddef.h>
#include <stdint.h>

#include "craft_dyn.h"

/* the language dyn RFC 8259 JSON parser & writer (spec/lib/json.md §5-§6). */

typedef enum sc_json_err_kind {
    SC_JSON_OK = 0,
    SC_JSON_UNEXPECTED_CHAR,
    SC_JSON_UNEXPECTED_EOF,
    SC_JSON_TRAILING_DATA,
    SC_JSON_BAD_ESCAPE,
    SC_JSON_BAD_SURROGATE,
    SC_JSON_BAD_UTF8,
    SC_JSON_BAD_NUMBER,
    SC_JSON_TOO_DEEP,
    SC_JSON_NOT_SERIALIZABLE,
    SC_JSON_CYCLE
} sc_json_err_kind;

typedef enum sc_json_int_overflow {
    SC_JSON_OVERFLOW_FLOAT = 0,
    SC_JSON_OVERFLOW_ERROR = 1
} sc_json_int_overflow;

typedef struct sc_json_parse_opts {
    uint32_t max_depth; /* 0 means 1 */
    sc_json_int_overflow int_overflow;
} sc_json_parse_opts;

typedef struct sc_json_write_opts {
    uint32_t indent; /* 0 = compact, >0 = pretty with `indent` spaces */
} sc_json_write_opts;

typedef struct sc_json_err {
    sc_json_err_kind kind;
    size_t offset; /* 0-based byte offset */
    size_t line;   /* 1-based line */
    size_t col;    /* 1-based byte column */
} sc_json_err;

int sc_json_parse(const uint8_t *buf, size_t len, const sc_json_parse_opts *opts,
                  sc_dyn *out, sc_json_err *err);
int sc_json_write(sc_dyn val, const sc_json_write_opts *opts,
                  char **out_buf, size_t *out_len, sc_json_err *err);
void sc_json_free(void *p);

#endif
