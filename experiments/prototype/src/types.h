#ifndef SAFEC_TYPES_H
#define SAFEC_TYPES_H

#include <stddef.h>

#include "ast.h"

typedef enum TyKind {
    TY_ERR,
    TY_I8, TY_I16, TY_I32, TY_I64,
    TY_U8, TY_U16, TY_U32, TY_U64,
    TY_F32, TY_F64, TY_BOOL, TY_VOID, TY_STR, TY_NULL,
    TY_PTR, TY_OWN, TY_REF, TY_MUT, TY_SLICE, TY_ARRAY,
    TY_STRUCT, TY_FN
} TyKind;

typedef struct Type Type;
struct Type {
    TyKind k;
    const Type *elem;      /* PTR OWN REF MUT SLICE ARRAY; FN: result type */
    const char *life;      /* REF MUT SLICE: lifetime name, or NULL */
    unsigned long long n;  /* ARRAY: length */
    const Node *decl;      /* STRUCT: I_STRUCT; FN: I_FN or I_EXTERN */
    const Type **ps;       /* FN: parameter types */
    int np;
    int unsafe;            /* FN: unsafe to call */
};

const Type *ty_prim(TyKind k);
const Type *ty_prim_name(const char *s);
const Type *ty_ctor(Arena *ar, TyKind k, const Type *elem, const char *life);
const Type *ty_array(Arena *ar, const Type *elem, unsigned long long n);
const Type *ty_struct(Arena *ar, const Node *decl);
const Type *ty_fn(Arena *ar, const Node *decl, const Type **ps, int np,
                  const Type *ret, int unsafe);

int ty_eq(const Type *a, const Type *b);
int ty_assignable(const Type *from, const Type *to);
int ty_is_int(const Type *t);
int ty_is_signed(const Type *t);
int ty_is_float(const Type *t);
int ty_is_numeric(const Type *t);
int ty_bits(TyKind k);
int ty_fits(TyKind k, int neg, unsigned long long mag);
void ty_str(const Type *t, char *buf, size_t n);

int lit_parse(const char *s, unsigned long long *mag);
int lit_is_float(const char *s);
int str_decode(const char *lit, unsigned char *out, size_t *n);

#endif
