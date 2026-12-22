/* opaque.h - cinclude translator fixture (M2f f34).

   Q74 opaque foreign types: an incomplete tag, a bit-field aggregate, a
   flexible array member and an aggregate with a member of unmapped type.
   Q202: an aggregate with a vector member is not translated at all (E402),
   and neither is a vector typedef. */

#ifndef SC_CINC_OPAQUE_H
#define SC_CINC_OPAQUE_H

struct Opaque;                         /* incomplete: opaque */
typedef struct Opaque Opaque;
typedef struct Opaque *OpaquePtr;      /* pointer to the opaque type is fine */
struct Opaque *opaque_new(void);
void opaque_free(struct Opaque *o);

struct Bits {                          /* bit-fields: opaque */
    unsigned a : 3;
    unsigned b : 5;
};

struct Flex {                          /* flexible array member: opaque */
    int n;
    char data[];
};

struct Wide {                          /* a member of unmapped type: opaque */
    long double ld;
};

typedef long double ld_t;              /* long double has no Craft type */

struct VecBox {                        /* Q202: E402, not translated */
    float lanes __attribute__((vector_size(16)));
};

typedef float v4sf __attribute__((vector_size(16)));   /* Q202 at top level */

typedef int wide_t __attribute__((__mode__(__V4SF__)));  /* an unmodelled mode */

#endif
