#ifndef SC_TOOLS_TEXT_H
#define SC_TOOLS_TEXT_H

#include "base.h"

/* Read an entire file into a malloc-owned NUL-terminated buffer. */
char *tool_read_file(const char *path, size_t *len);

/* Collect .craft files from files/directories (recursively). The returned
   array and strings are malloc-owned; entries are sorted lexicographically. */
char **tool_collect_craft(const char **paths, size_t npaths, size_t *n);
void tool_free_list(char **v, size_t n);

/* Recursive mkdir -p for a directory path. Returns 0 on success. */
int tool_mkdirs(const char *path);

/* True when path ends in .craft. */
bool tool_is_craft_path(const char *path);

/* Percent-decoding and file URI helpers for the language server. */
char *tool_uri_to_path(const char *uri);
char *tool_path_to_uri(const char *path);

#endif
