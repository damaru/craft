/* dup_common.h - shared declarations for the multi-header cinclude fixture. */
#ifndef SC_DUP_COMMON_H
#define SC_DUP_COMMON_H

typedef struct dup_handle dup_handle;
typedef unsigned long dup_size;
typedef int (*dup_cb)(int);
struct dup_pair { int a; int b; };
int dup_common_fn(dup_size n);

#endif
