#include "lower/names.h"

#include <stdio.h>
#include <string.h>

#include "lower/ctype.h"
#include "lower/ctype_int.h"
#include "lower/emit_int.h"
#include "lower/mono_int.h"
#include "lower/names_int.h"
#include "sema/generics.h"
#include "sema/prelude.h"
#include "sema/scope.h"
#include "syntax/ast.h"

/* lower names (D6, Q70). */

static const char *sym_text(const TyCtx *tc, Sym s) {
    if (!s)
        return "";
    if (tc) {
        const char *p = tyctx_sym_str(tc, s);

        if (p && p[0])
            return p;
    }
    {
        const char *p = intern_str_any(s);

        return p ? p : "";
    }
}

const char *name_escape(Arena *a, const char *id, const NameSet *hdr) {
    if (!id || !id[0])
        return "";
    if (!a) {
        static char buf[256];

        if (cname_reserved(id))
            snprintf(buf, sizeof buf, "sc_X%s", id);
        else
            snprintf(buf, sizeof buf, "%s", id);
        return buf;
    }
    return cname_escape(a, id, hdr);
}

const char *name_unit_path_of(const struct HirDef *d, const Cw *w) {
    const HirUnit *u = d ? d->unit : NULL;
    const Module *m = u ? u->mod : NULL;

    if (m) {
        if (m->rel && m->rel[0])
            return m->rel;
        if (m->path && m->path[0])
            return m->path;
    }
    return w ? cw_unit_path(w) : NULL;
}

const char *name_exact(const struct HirDef *d) {
    const char *t;

    if (!d)
        return "";
    if (lv_def_has_fn_payload(d) && d->as.fn.cname && d->as.fn.cname[0])
        return d->as.fn.cname;
    if (d->cname && d->cname[0])
        return d->cname;
    t = intern_str_any(d->name);
    return t ? t : "";
}

static const char *def_text(const Emit *e, const struct HirDef *d) {
    return sym_text(e ? e->tc : NULL, d ? d->name : 0);
}

static bool exact_def(const struct HirDef *d) {
    const char *t;

    if (!d)
        return false;
    if (d->flags & DF_EXPORT_C)
        return true;
    if (d->kind == DK_FOREIGN_FN || d->kind == DK_FOREIGN_TYPE)
        return true;
    if ((d->flags & DF_CINCLUDE) != 0 && d->cname && d->cname[0])
        return true;
    if ((d->kind == DK_VAR || d->kind == DK_CONST) && (d->flags & DF_FOREIGN))
        return true;
    if (d->kind == DK_FN && !d->parent) {
        t = intern_str_any(d->name);
        if (t && strcmp(t, "main") == 0)
            return true;
    }
    return false;
}

static bool const_arg_unsigned(const struct HirDef *def, uint32_t idx) {
    const HirDefs *ps = NULL;
    uint32_t i, k = 0;

    if (def && (def->kind == DK_FN || def->kind == DK_METHOD) && def->as.fn.params.v)
        ps = &def->as.fn.params;
    if (!ps)
        return false;
    for (i = 0; i < ps->n; i++) {
        const HirDef *p = ps->v[i];
        const Type *t;

        if (!p || p->kind != DK_CPARAM)
            continue;
        if (k++ != idx)
            continue;
        t = p->ty;
        if (!t && p->as.local.ty)
            t = p->as.local.ty->ty;
        if (t && t->kind == TY_PRIM && t->prim != P_BOOL)
            return !prim_is_signed((PrimKind)t->prim);
        return false;
    }
    return false;
}

static void mg_type_arg(Mangler *m, Emit *e, const Type *t) {
    const char *code = e && e->cw ? cty_type_code(e->cw, t) : "P3err";

    mg_arg_type(m, code ? code : "P3err");
}

static void mg_inst_args(Mangler *m, Emit *e, const struct HirDef *def, const Inst *in) {
    uint32_t i, n = 0, nc = 0;

    if (!in)
        return;
    (void)inst_targs(in, &n);
    (void)inst_cargs(in, &nc);
    if (n == 0 && nc == 0)
        return;
    mg_gen_begin(m);
    for (i = 0; i < n; i++)
        mg_type_arg(m, e, in->targs[i]);
    for (i = 0; i < nc; i++) {
        const ConstTerm *c = in->cargs[i];
        int64_t v = 0;
        bool uns;

        if (c) {
            if (c->k == CONST_VAL)
                v = (int64_t)c->val;
            else if (c->k == CONST_NEUTRAL)
                v = (int64_t)c->nf_hash;
            else if (c->k == CONST_VAR)
                v = (int64_t)c->val;
            else
                v = (int64_t)c->idx;
        }
        uns = const_arg_unsigned(def, i);
        mg_arg_const(m, uns ? (int64_t)(uint64_t)v : v, uns);
    }
    mg_gen_end(m);
}

/* Receiver type of a method. A canonical declaration imported from another
   unit may carry neither `parent` nor an elaborated `self_ty`; derive the
   head from the declaration's type head and its own unit scope so the C
   name includes the receiver component in every unit. */
const struct HirDef *name_method_recv(Emit *e, const struct HirDef *d) {
    const struct HirDef *recv;

    if (!d || d->kind != DK_METHOD)
        return NULL;
    recv = d->parent ? d->parent : d->as.fn.self_ty;
    if (recv && recv->name)
        return recv;
    if (d->ast && d->ast->kind == NK_FN && d->ast->a &&
        d->ast->a->kind == NK_TYPE_HEAD) {
        Sym tn = d->ast->a->name;

        recv = (d->unit && d->unit->scope)
                   ? scope_member(d->unit->scope, tn)
                   : NULL;
        if (!recv && e && e->sema)
            recv = prelude_prim(e->sema, tn);
        if (recv)
            return recv;
    }
    return NULL;
}

/* The receiver type component of a method's C name. Interface stubs and
   implementation bindings can reach lowering without `parent`/`self_ty` filled
   (the.sci reader keeps the type head in the method AST/parameters), so
   recover the head name from the resolved declaration, the AST type head or
   the first parameter's pointee; all spell the same base type name the
   defining unit used. */
static const char *method_recv_text(Emit *e, const struct HirDef *d) {
    const struct HirDef *recv;
    const char *t;
    TyCtx *tc = e ? e->tc : NULL;

    if (!d)
        return NULL;
    recv = name_method_recv(e, d);
    if (recv && recv->name) {
        t = sym_text(tc, recv->name);
        if (t && *t)
            return t;
    }
    if (d->ast && d->ast->kind == NK_FN && d->ast->a &&
        d->ast->a->kind == NK_TYPE_HEAD && d->ast->a->name) {
        t = sym_text(tc, d->ast->a->name);
        if (t && *t)
            return t;
    }
    if (d->as.fn.params.n > 0) {
        const struct HirDef *p = d->as.fn.params.v[0];

        if (p && p->kind == DK_PARAM) {
            const Type *pt = p->ty ? p->ty
                                   : (p->as.local.ty ? p->as.local.ty->ty : NULL);

            if (pt) {
                const TyHost *h;
                Sym s;

                pt = ty_prune(pt);
                while (pt && pt->kind == TY_CONST)
                    pt = ty_prune(pt->elem);
                if (pt && (pt->kind == TY_REF || pt->kind == TY_MUT ||
                           pt->kind == TY_OWN))
                    pt = ty_prune(pt->elem);
                while (pt && pt->kind == TY_CONST)
                    pt = ty_prune(pt->elem);
                h = tc ? tyctx_host(tc) : NULL;
                s = (h && h->name && pt && pt->kind == TY_ADT && pt->decl)
                        ? h->name(h->self, pt->decl) : 0;
                if (s) {
                    t = sym_text(tc, s);
                    if (t && *t)
                        return t;
                }
            }
        }
    }
    return NULL;
}

static const char *mangle_def(Emit *e, const struct HirDef *d, const Inst *in) {
    Arena *a = e && e->cw ? cw_arena(e->cw) : (e ? emit_get_arena(e) : NULL);
    Mangler *m;
    const char *path, *nm;

    if (!d)
        return "";
    if (exact_def(d) &&
        !(e && e->o && e->o->test_mode && d->kind == DK_FN &&
          strcmp(def_text(e, d), "main") == 0))
        return name_exact(d);
    if (!a) {
        if (exact_def(d))
            return name_exact(d);
        return "";
    }
    m = mg_new(a);
    path = name_unit_path_of(d, e ? e->cw : NULL);
    if (path && path[0])
        mg_unit_path(m, path);
    nm = def_text(e, d);
    if (!nm || !nm[0])
        nm = "anon";
    if (d->kind == DK_TEST) {
        char *safe = arena_alloc(a, strlen(nm) + 32);
        size_t i = 0, o = 0;
        if (safe) {
            for (i = 0; nm[i] && o < 48; i++) {
                unsigned char c = (unsigned char)nm[i];
                if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_')
                    safe[o++] = (char)c;
                else
                    safe[o++] = '_';
            }
            snprintf(safe + o, strlen(nm) + 32 - o, "_%u", (unsigned)d->pos.off);
            nm = safe;
        }
    }
    if (d->kind == DK_METHOD) {
        const char *rt = method_recv_text(e, d);

        if (rt && *rt)
            mg_comp(m, MK_TYPE, rt);
        mg_comp(m, MK_METHOD, nm);
    } else if (d->kind == DK_STRUCT || d->kind == DK_UNION || d->kind == DK_ENUM ||
               d->kind == DK_ALIAS) {
        mg_comp(m, MK_TYPE, nm);
    } else if (d->kind == DK_FIELD || d->kind == DK_VARIANT) {
        if (d->parent && d->parent->name)
            mg_comp(m, MK_TYPE, sym_text(e ? e->tc : NULL, d->parent->name));
        mg_comp(m, d->kind == DK_VARIANT ? MK_TYPE : MK_FN, nm);
    } else if (d->kind == DK_PARAM || d->kind == DK_LOCAL) {
        mg_comp(m, MK_FN, nm);
    } else {
        mg_comp(m, MK_FN, nm);
    }
    mg_inst_args(m, e, d, in);
    return mg_finish(m);
}

const char *name_def(Emit *e, const struct HirDef *d) {
    if (!d)
        return "";
    if (d->kind == DK_FIELD)
        return name_field(e, d);
    return mangle_def(e, d, NULL);
}

const char *name_inst(Emit *e, const struct Inst *in) {
    if (!in)
        return "";
    return mangle_def(e, in->def ? (const struct HirDef *)in->def : NULL, in);
}

const char *mono_inst_name(Mono *m, const Inst *in) {
    MonoEnt *ent;
    Emit e;
    Cw *cw;
    const char *nm;

    if (!m || !in)
        return NULL;
    ent = mono_find_ent(m, in);
    if (ent && ent->cname)
        return ent->cname;
    cw = cw_new(m->a, NULL, "", false);
    cw_set_tyctx(cw, m->tc);
    memset(&e, 0, sizeof e);
    e.cw = cw;
    e.tc = m->tc;
    e.mono = m;
    nm = name_inst(&e, in);
    if (!nm)
        return NULL;
    if (ent)
        ((MonoEnt *)ent)->cname = nm;
    return nm;
}

const char *name_local(Emit *e, const SirLocalDecl *local, uint32_t idx) {
    Arena *a;
    const char *raw, *base;
    Sym s = local ? local->name : 0;
    uint32_t i;

    if (!e || !e->cw)
        return "";
    a = cw_arena(e->cw);
    if (e->name_body != (const void *)e->body) {
        e->name_body = (const void *)e->body;
        e->nname_loc = 0;
    }
    raw = sym_text(e->tc, s);
    if (!raw || !raw[0]) {
        char buf[32];

        snprintf(buf, sizeof buf, "tmp_%u", (unsigned)idx);
        base = arena_strndup(a, buf, strlen(buf));
    } else {
        base = cname_escape(a, raw, e->hdr);
    }
    /* A shadowed local cannot repeat a C name when all locals live at
       the top of the function (D1). The first keeps its name; later ones get
       a deterministic index suffix. */
    for (i = 0; s && i < e->nname_loc; i++)
        if (e->name_loc[i].sym == s) {
            char buf[64];
            const char *suf;

            snprintf(buf, sizeof buf, "%s_%u", base, (unsigned)idx);
            suf = arena_strndup(a, buf, strlen(buf));
            return suf;
        }
    if (s) {
        if (e->nname_loc == e->capname_loc) {
            uint32_t cap = e->capname_loc ? e->capname_loc * 2 : 16;
            void *nv = arena_alloc(a, (size_t)cap * sizeof *e->name_loc);

            if (e->nname_loc)
                memcpy(nv, e->name_loc, (size_t)e->nname_loc * sizeof *e->name_loc);
            e->name_loc = nv;
            e->capname_loc = cap;
        }
        e->name_loc[e->nname_loc].sym = s;
        e->name_loc[e->nname_loc].name = base;
        e->nname_loc++;
    }
    return base;
}

const char *name_block_label(Emit *e, uint32_t block) {
    Arena *a = e && e->cw ? cw_arena(e->cw) : NULL;
    char buf[32];

    snprintf(buf, sizeof buf, "sc_bb%u", (unsigned)block);
    if (!a)
        return "";
    return arena_strndup(a, buf, strlen(buf));
}

const char *name_field(Emit *e, const struct HirDef *field) {
    Arena *a = e && e->cw ? cw_arena(e->cw) : NULL;
    const char *raw = sym_text(e ? e->tc : NULL, field ? field->name : 0);

    if (!raw || !raw[0])
        return "_";
    if (field && field->parent && (field->parent->flags & DF_CINCLUDE) != 0)
        return a ? arena_strndup(a, raw, strlen(raw)) : raw;
    if (!a) {
        static char buf[256];

        if (cname_reserved(raw))
            snprintf(buf, sizeof buf, "sc_X%s", raw);
        else
            snprintf(buf, sizeof buf, "%s", raw);
        return buf;
    }
    return cname_escape(a, raw, e ? e->hdr : NULL);
}

const char *name_type_component(Emit *e, const Type *t) {
    if (!e || !e->cw)
        return "P3err";
    return cty_type_code(e->cw, t);
}

const char *name_type_arg(Emit *e, const Type *t) {
    return name_type_component(e, t);
}

const char *name_helper(Emit *e, const char *op, const Type *const *targs, uint32_t n) {
    if (!e || !e->cw)
        return NULL;
    return cty_helper_name(e->cw, op, targs, n, NULL, 0);
}
