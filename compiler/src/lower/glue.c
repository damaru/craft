#include "lower/glue.h"

#include <string.h>

#include "lower/emit_int.h"
#include "sema/traits.h"

bool glue_needs_drop(const Type *t) {
    const Type *p = t ? ty_prune(t) : NULL;

    if (!p)
        return false;
    switch (p->kind) {
    case TY_OWN:
        return true;
    case TY_ARRAY:
        return p->elem ? glue_needs_drop(p->elem) : false;
    case TY_TUPLE: {
        uint32_t i;
        for (i = 0; i < p->n; i++)
            if (glue_needs_drop(p->kids[i]))
                return true;
        return false;
    }
    case TY_ADT: {
        uint32_t i;
        for (i = 0; i < p->n; i++)
            if (glue_needs_drop(p->kids[i]))
                return true;
        return false;
    }
    default:
        return false;
    }
}
