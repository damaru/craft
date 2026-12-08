#ifndef SC_BASE_JSON_H
#define SC_BASE_JSON_H

#include "base.h"

/* Writes a JSON string body, without the surrounding quotes: control bytes,
 * quote and backslash are escaped, and each invalid UTF-8 byte becomes
 * \ufffd. */
void json_escape(FILE *out, const char *s);

/* Writes a complete JSON string, quotes included. */
void json_str(FILE *out, const char *s);

#endif
