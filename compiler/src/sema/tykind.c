#include "sema/types.h"

static const char *const kind_names[TY_COUNT] = {
    "error", "prim", "str",
    "ptr", "const",
    "own", "gc", "ref", "mut",
    "slice", "slice_mut", "array", "tuple", "fn",
    "adt",
    "dyn",
    "param",
    "vec", "mask",
    "var"
};

const char *ty_kind_name(TyKind k) {
    if ((unsigned)k >= (unsigned)TY_COUNT)
        return "?";
    return kind_names[k];
}
