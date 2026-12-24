#ifndef SC_JSON_FLOAT_H
#define SC_JSON_FLOAT_H

#include <stddef.h>

/* Locale-independent decimal parsing and JSON float formatting for the
 * runtime/json C99 scanner and printer. */

/* Parse a decimal number (JSON number grammar) into a binary64.  Returns 1
 * and stores the value (possibly a signed zero or subnormal), or 0 when the
 * value overflows to infinity (the caller reports BadNumber). */
int scj_parse_f64(const char *s, size_t len, double *out);

/* Format a finite double as JSON float text (spec/lib/json.md §6.2) into
 * OUT (capacity CAP >= 40); returns the number of bytes written. */
size_t scj_fmt_f64(double x, char *out, size_t cap);

#endif
