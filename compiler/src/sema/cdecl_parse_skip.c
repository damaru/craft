/* Skipping and error recovery for the C declaration reader
   (cdecl.h, M2f f05).

   This file exists so that the reader can be pointed at any system header.
   Whatever it cannot represent is recorded once, with a reason, and the
   tokens are walked past; the parse then continues with the next
   declaration.  Nothing here reports a Craft diagnostic, nothing aborts, and
   every skip helper stops at end of input, so no caller can loop.

   Recorded here:

     __attribute__((...)), __declspec(...), _Alignas(...)   ATTR_* findings
     __attribute__((mode(...)))  ATTR_MODE                  the declared type
     __extension__                                          a no-op prefix
     asm / __asm__ (a label or a register name)             CSK_ASM
     a function body or an initialiser                      CSK_BODY
     _Static_assert(...)                                    CSK_STATIC_ASSERT
     unbalanced or unexpected tokens                        CSK_RECOVERED

   Deliberately not here: deciding what a skip means for a program.  A skip
   is a status the caller reads; whether it becomes an error, a warning or an
   opaque type is the caller's business (cmap_decls.c, cinclude.c). */

#include "cdecl.h"

#include <string.h>

const char *cskip_text(CSkipKind k) {
    switch (k) {
    case CSK_NONE: return "nothing was skipped";
    case CSK_UNKNOWN_TYPE: return "a C type with no Craft mapping";
    case CSK_ATTRIBUTE: return "an attribute with no meaning for the translation";
    case CSK_BODY: return "a body or an initialiser, which is not translated";
    case CSK_ASM: return "an asm label, which is not translated";
    case CSK_STATIC_ASSERT: return "a _Static_assert, recorded but not checked";
    case CSK_VECTOR: return "a GCC/Clang vector type (Q202)";
    case CSK_RECOVERED: return "tokens the reader could not use";
    case CSK_LIMIT: return "a limit of the reader stopped it";
    case CSK_OTHER: return "a construct the reader does not model";
    }
    return "a construct the reader does not model";
}

void cskip_add(CUnit *u, CSkipKind kind, Sym name, const char *reason, CPos pos) {
    CSkip *s;

    if (!u || kind == CSK_NONE)
        return;
    if (u->nskips == u->capskips) {
        uint32_t cap = u->capskips ? u->capskips * 2 : 16;
        CSkip *v = arena_alloc(u->ar, cap * sizeof *v);

        if (u->nskips)
            memcpy(v, u->skips, u->nskips * sizeof *v);
        u->skips = v;
        u->capskips = cap;
    }
    s = &u->skips[u->nskips++];
    s->kind = kind;
    s->name = name;
    s->reason = reason ? reason : cskip_text(kind);
    s->pos = pos;
}

/* Consumes one balanced `( ... )` (or `[ ... ]`) group, `open` given. */
static void balanced(CParse *p, const char *open, const char *close) {
    uint32_t depth = 0;

    while (cparse_peek(p, 0)->kind != CTK_EOF) {
        if (cparse_at(p, open))
            depth++;
        else if (cparse_at(p, close)) {
            depth--;
            if (depth == 0) {
                cparse_advance(p);
                return;
            }
        }
        cparse_advance(p);
    }
}

/* ------------------------------------------------------ the mode attribute */

/* A GCC `mode` attribute (GCC "Type Attributes") fixes the machine mode of
   the declared type.  glibc writes `typedef int register_t __attribute__
   ((__mode__ (__word__)))`; `__word__` is the pointer-sized integer, so the
   type is `long`, not `int`.  An integer mode keeps the signedness of the
   annotated type and takes the width of the mode; a float mode names the
   float type.  Returns the type the attribute denotes, or NULL with *why
   naming what could not be modelled — the caller refuses the declaration
   with that reason rather than keeping the unannotated type. */
CType *cparse_mode_type(CParse *p, CType *base, const CTok *mode, const char **why) {
    const char *s;
    uint32_t n;
    CType *r;
    CTyKind k = CTY_ERROR;
    bool uns;

    *why = "a mode attribute this reader does not model";
    if (!mode || !mode->p || !base)
        return NULL;
    r = ctype_resolve(base);
    if (!r)
        return NULL;
    switch (r->kind) {
    case CTY_UCHAR: case CTY_USHORT: case CTY_UINT: case CTY_ULONG:
    case CTY_ULONGLONG: case CTY_BOOL:
        uns = true;
        break;
    case CTY_CHAR: case CTY_SCHAR: case CTY_SHORT: case CTY_INT:
    case CTY_LONG: case CTY_LONGLONG:
    case CTY_FLOAT: case CTY_DOUBLE: case CTY_LDOUBLE: case CTY_INT128:
        uns = false;
        break;
    default:
        *why = "a mode attribute on a type that is not a basic type";
        return NULL;
    }
    s = mode->p;
    n = mode->n;
    if (n > 4 && s[0] == '_' && s[1] == '_' && s[n - 1] == '_' && s[n - 2] == '_') {
        s += 2;
        n -= 4;
    }
    if (n == 2 && memcmp(s, "QI", 2) == 0)
        k = r->kind == CTY_CHAR ? CTY_CHAR : uns ? CTY_UCHAR : CTY_SCHAR;
    else if (n == 2 && memcmp(s, "HI", 2) == 0)
        k = uns ? CTY_USHORT : CTY_SHORT;
    else if (n == 2 && memcmp(s, "SI", 2) == 0)
        k = uns ? CTY_UINT : CTY_INT;
    else if (n == 2 && memcmp(s, "DI", 2) == 0)
        k = uns ? CTY_ULONGLONG : CTY_LONGLONG;
    else if (n == 2 && memcmp(s, "TI", 2) == 0)
        k = CTY_INT128;
    else if (n == 4 && memcmp(s, "word", 4) == 0)
        k = uns ? CTY_ULONG : CTY_LONG;
    else if (n == 4 && memcmp(s, "byte", 4) == 0)
        k = r->kind == CTY_CHAR ? CTY_CHAR : uns ? CTY_UCHAR : CTY_SCHAR;
    else if (n == 7 && memcmp(s, "pointer", 7) == 0)
        k = uns ? CTY_ULONG : CTY_LONG;
    else if (n == 2 && memcmp(s, "SF", 2) == 0)
        k = CTY_FLOAT;
    else if (n == 2 && memcmp(s, "DF", 2) == 0)
        k = CTY_DOUBLE;
    else if (n == 2 && memcmp(s, "XF", 2) == 0)
        k = CTY_LDOUBLE;
    else
        return NULL;
    *why = NULL;
    {
        CType *t = ctype_new(p, k);

        t->q = base->q;
        t->pos = base->pos;
        return t;
    }
}

/* A mode attribute the reader cannot model: the declared type becomes the
   error type and the refusal is recorded with the declared name and the
   reason, never left as the silently unannotated type. */
CType *cparse_mode_fail(CParse *p, Sym name, CPos pos, const char *why) {
    CType *t = ctype_new(p, CTY_ERROR);

    cskip_add(p->u, CSK_ATTRIBUTE, name,
              why ? why : "a mode attribute this reader does not model", pos);
    t->pos = pos;
    return t;
}

uint32_t cparse_attributes(CParse *p) {
    uint32_t found = 0;

    p->attr_mode = NULL;
    for (;;) {
        CPos pos = cpos(p);
        bool vec = false;
        const CTok *mode = NULL;

        if (cparse_accept(p, "__extension__") || cparse_accept(p, "__extension")) {
            /* A no-op prefix on a declaration or an expression. */
            continue;
        }
        if (cparse_at(p, "__attribute__") || cparse_at(p, "__attribute")) {
            cparse_advance(p);
            if (cparse_at(p, "(")) {
                uint32_t depth = 0, save = p->i;
                /* Peek for vector_size or mode without consuming, then
                   consume the whole group: the group is a list of
                   attributes, not one. */
                for (;;) {
                    if (cparse_at(p, "("))
                        depth++;
                    else if (cparse_at(p, ")")) {
                        depth--;
                        if (depth == 0) {
                            cparse_advance(p);
                            break;
                        }
                    } else if (ctok_is(cparse_peek(p, 0), "vector_size") ||
                               ctok_is(cparse_peek(p, 0), "__vector_size__"))
                        vec = true;
                    else if ((ctok_is(cparse_peek(p, 0), "mode") ||
                              ctok_is(cparse_peek(p, 0), "__mode__")) &&
                             ctok_is(cparse_peek(p, 1), "(") &&
                             cparse_peek(p, 2)->kind == CTK_IDENT)
                        mode = cparse_peek(p, 2);
                    if (cparse_peek(p, 0)->kind == CTK_EOF)
                        break;
                    cparse_advance(p);
                }
                (void)save;
            }
            if (vec) {
                found |= ATTR_VECTOR;
                cskip_add(p->u, CSK_VECTOR, 0,
                          "a __attribute__((vector_size)) type has no Craft mapping "
                          "(Q202)", pos);
            } else if (mode) {
                /* The mode fixes the declared type itself; the caller applies
                   it (mode_type) or refuses the declaration with a reason. */
                found |= ATTR_MODE;
                if (!p->attr_mode)
                    p->attr_mode = mode;
            } else {
                cskip_add(p->u, CSK_ATTRIBUTE, 0,
                          "a C attribute with no meaning for the translation", pos);
            }
            continue;
        }
        if (cparse_at(p, "__declspec") || cparse_at(p, "_Alignas") ||
            cparse_at(p, "__asm__") || cparse_at(p, "__asm") ||
            cparse_at(p, "asm") || cparse_at(p, "alignas")) {
            const CTok *t = cparse_peek(p, 0);
            bool is_asm = ctok_is(t, "asm") || ctok_is(t, "__asm__") ||
                          ctok_is(t, "__asm");

            cparse_advance(p);
            if (cparse_at(p, "("))
                balanced(p, "(", ")");
            cskip_add(p->u, is_asm ? CSK_ASM : CSK_ATTRIBUTE, 0,
                      is_asm ? "an asm label is not translated"
                             : "a C attribute with no meaning for the translation", pos);
            continue;
        }
        return found;
    }
}

bool cparse_skip_balanced(CParse *p) {
    if (!cparse_at(p, "{"))
        return false;
    balanced(p, "{", "}");
    return true;
}

void cparse_recover(CParse *p) {
    uint32_t depth = 0;

    while (cparse_peek(p, 0)->kind != CTK_EOF) {
        if (cparse_at(p, "(") || cparse_at(p, "[") || cparse_at(p, "{"))
            depth++;
        else if (cparse_at(p, ")") || cparse_at(p, "]")) {
            if (depth)
                depth--;
        } else if (cparse_at(p, "}")) {
            if (depth == 0)
                return;         /* leave the brace to the caller */
            depth--;
        } else if (depth == 0 && cparse_at(p, ";")) {
            cparse_advance(p);
            return;
        }
        cparse_advance(p);
    }
}

void cparse_static_assert(CParse *p) {
    CPos pos = cpos(p);

    cparse_advance(p);                   /* _Static_assert */
    if (cparse_at(p, "("))
        balanced(p, "(", ")");
    cparse_accept(p, ";");
    cskip_add(p->u, CSK_STATIC_ASSERT, 0,
              "a _Static_assert is recorded but not checked", pos);
}
