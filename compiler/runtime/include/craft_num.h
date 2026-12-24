#ifndef SC_CRAFT_NUM_H
#define SC_CRAFT_NUM_H

#include <stddef.h>
#include <stdint.h>

/* Locale-independent, correctly rounded decimal float parsers (spec/lib/num.md
 * §6.3, §9).  Each returns 1 with *out set, or 0 with *kind set to
 * 0 (Empty) or 1 (InvalidDigit) and *at to the offending byte offset. */

int sc_num_parse_f64(const uint8_t *p, size_t n, double *out,
                     int *kind, size_t *at);
int sc_num_parse_f32(const uint8_t *p, size_t n, float *out,
                     int *kind, size_t *at);

#endif /* SC_CRAFT_NUM_H */
