#ifndef SAFEC_VM_H
#define SAFEC_VM_H

#include <setjmp.h>
#include <stdio.h>

#include "ast.h"

/* Syntax categories of tokens (spec 3.5). CAT_ANY is the general token and
 * accepts every category where it is used as a requirement. */
typedef enum Cat {
    CAT_ANY,
    CAT_EXPR,
    CAT_STMT,
    CAT_DECL,
    CAT_TYPE,
    CAT_IDENT
} Cat;

typedef enum VKind {
    V_VOID,
    V_I64,
    V_U64,
    V_BOOL,
    V_STR,
    V_TOKEN
} VKind;

typedef struct Value {
    VKind k;
    int w;   /* integer width in bits (spec 4.1), 0 when untyped; set by coerce and casts */
    union {
        long long i;
        unsigned long long u;
        int b;
        struct {
            const char *p;
            size_t n;
        } s;
        struct {
            const Node *root;
            Cat cat;
            const char *qfile;
            int qline;
        } t;
    } as;
} Value;

typedef struct Vm Vm;

/* jb is the longjmp target of vm_error; the caller of vm_new sets it with setjmp. */
Vm *vm_new(Arena *ar, FILE *err, unsigned long long fuel, jmp_buf *jb);
void vm_free(Vm *vm);

/* Makes a compile-time function or a top-level constant visible to later evaluation. */
void vm_register(Vm *vm, Node *item);
/* Names the runtime context that starts the next evaluation, for the call path. */
void vm_set_root(Vm *vm, const char *fn, const char *file, int line);

int vm_has_fn(const Vm *vm, const char *name);
Value vm_eval(Vm *vm, const Node *e);
int vm_bool(Vm *vm, const Node *e);
/* A scalar value as a literal node; NULL for tokens and void. */
Node *vm_value_node(Vm *vm, Value v, const Node *at);
unsigned long long vm_steps(const Vm *vm);

/* Reports FILE:LINE: error: MSG, the call path, and does not return. */
_Noreturn void vm_error(Vm *vm, const char *file, int line, const char *fmt, ...);

const char *vm_cat_name(Cat c);
int cat_accepts(Cat want, Cat have);
int cat_of_name(const char *s, Cat *out);

#endif
