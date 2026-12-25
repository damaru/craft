#include "lower/emit_int.h"
#include "lower/emit_foreign.h"
#include "lower/mono.h"

#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "base/intern.h"
#include "base/strbuf.h"
#include "lower/cconst.h"
#include "syntax/ast.h"

/* call lowering. Direct the language calls (generic instances through
   mono_request), indirect function pointers, foreign calls with variadics
   and their C prototypes, pub imports as extern prototypes, and intrinsic
   calls for the core rows this stage owns. Summary notes are fed here and
   in reqcall.c. */

static const char *sym_text(Emit *e, Sym s) {
    const TyCtx *tc = NULL;
    const char *t;

    if (!s)
        return "";
    if (e) {
        if (e->tctx)
            tc = e->tctx;
        else if (e->sema_tc && e->sema_tc->tctx)
            tc = e->sema_tc->tctx;
        else if (e->cw)
            tc = cw_tyctx(e->cw);
    }
    t = tc ? tyctx_sym_str(tc, s) : intern_str_any(s);
    return t ? t : "";
}

static bool foreign_def(const HirDef *d) {
    if (!d)
        return false;
    if (d->kind == DK_FOREIGN_FN || d->kind == DK_FOREIGN_TYPE)
        return true;
    if ((d->flags & DF_CINCLUDE) != 0)
        return true;
    if ((d->flags & DF_FOREIGN) != 0)
        return true;
    /* A hand-written or prelude bodyless unsafe declaration names a C
       function; an imported module stub has no source AST and its unit owns
       the definition (or an intrinsic). */
    if (d->kind == DK_FN && !lv_fn_body(d) && (d->flags & DF_UNSAFE) &&
        d->ast != NULL)
        return true;
    return false;
}

static const char *foreign_cname(Emit *e, const HirDef *def) {
    const char *n = lv_def_cname(def);

    if (n && *n)
        return n;
    n = sym_text(e, def ? def->name : 0);
    return n;
}

static bool sig_variadic(const HirDef *def) {
    const Type *ft;

    if (!def)
        return false;
    if (def->ast && def->ast->kind == NK_FN &&
        (def->ast->flags & NF_VARIADIC) != 0)
        return true;
    ft = lv_def_type(def);
    return ft && ft->kind == TY_FN && (ft->aux & FN_VARIADIC) != 0;
}

/* Thread-binding runtime functions are declared by craft_thread.h, whose
   prototypes use the opaque storage types of spec/bindings.md §2.2. A unit
   that calls them (including a monomorphised std/sync or std/atomic generic)
   includes that header so the typed opaque declarations resolve to the same C
   types as the runtime ABI. */
static bool thread_binding_name(const char *name) {
    if (!name)
        return false;
    return strncmp(name, "sc_scope_", 9) == 0 ||
           strncmp(name, "sc_task_", 8) == 0 ||
           strncmp(name, "sc_thread_", 10) == 0 ||
           strcmp(name, "sc_checkpoint") == 0 ||
           strcmp(name, "sc_sleep_ms") == 0 ||
           strncmp(name, "sc_mutex_", 9) == 0 ||
           strncmp(name, "sc_rwlock_", 10) == 0 ||
           strncmp(name, "sc_cond_", 8) == 0 ||
           strncmp(name, "sc_atomic", 9) == 0 ||
           strncmp(name, "sc_chan_", 8) == 0 ||
           strcmp(name, "sc_select") == 0 ||
           strcmp(name, "sc_select_biased") == 0;
}

static bool emit_proto(Emit *e, const HirDef *def, const char *name,
                       const char *storage, bool from_type) {
    Cw *w = e ? e->cw : NULL;
    Sb sb;
    const Type *ft = NULL, *rt = NULL;
    const HirDef *const *ps = NULL;
    const Type *const *tys = NULL;
    const char *rs;
    uint32_t i, np = 0;
    bool variadic;
    char key[256];

    (void)from_type;
    if (!w || !def || !name || !*name)
        return false;
    if (thread_binding_name(name))
        cw_include(w, "craft_thread.h", false);
    snprintf(key, sizeof key, "proto:%s", name);
    if (!cw_once_shared(w, key))
        return true;
    variadic = sig_variadic(def);
    ft = lv_def_type(def);
    if (!ft && e && e->sema_tc)
        ft = sema_sig_of(e->sema_tc, (HirDef *)def);
    if (ft && ft->kind == TY_FN) {
        rt = ft->elem;
        tys = ft->kids;
        np = ft->n;
    } else {
        rt = lv_fn_result(def);
        ps = lv_fn_params(def, &np);
    }
    sb_init(&sb);
    rs = emitx_type(e, rt);
    sb_printf(&sb, "%s%s %s(", storage ? storage : "", rs ? rs : "void", name);
    for (i = 0; i < np; i++) {
        const Type *pt = tys ? tys[i] : (ps ? lv_def_type(ps[i]) : NULL);
        const char *ps_str = emitx_type(e, pt);

        if (i)
            sb_puts(&sb, ", ");
        sb_puts(&sb, ps_str ? ps_str : "void");
    }
    if (variadic)
        sb_puts(&sb, np ? ", ..." : "...");
    else if (np == 0)
        sb_puts(&sb, "void");
    sb_puts(&sb, ");\n");
    cw_printf(w, CW_FOREIGN, "%s", sb_str(&sb));
    sb_free(&sb);
    return true;
}

bool emit_foreign_proto(Emit *e, const SirTerm *t, const HirDef *def) {
    const char *name;
    (void)t;
    if (!e || !def)
        return false;
    name = foreign_cname(e, def);
    if (!name || !*name)
        return false;
    if (def->flags & DF_CINCLUDE)
        return true;
    if (emit_is_c99_name(e, name))
        return true;
    if (def->unit && def->unit->provided && !lv_unit_has_runtime_defs(def->unit))
        return true;
    if (lv_fn_body(def) != NULL)
        return true;
    return emit_proto(e, def, name, "extern ", false);
}

bool emit_import_proto(Emit *e, const HirDef *def) {
    const char *name;

    if (!e || !def || !e->hu)
        return false;
    for (uint32_t ii = 0; ii < e->ninl_defs; ii++)
        if (e->inl_defs && e->inl_defs[ii] == def)
            return true;
    if (def->unit == e->hu || lv_fn_needs_mono(def))
        return false;
    if (foreign_def(def))
        return false;
    if (!def->ty && e->sema_tc)
        (void)sema_sig_of(e->sema_tc, (HirDef *)def);
    name = name_def(e, def);
    if (!name || !*name)
        return false;
    return emit_proto(e, def, name, "extern ", false);
}

bool emit_pub_import_proto(Emit *e, const HirDef *def) {
    if (!e || !def || !(def->flags & DF_PUB))
        return false;
    return emit_import_proto(e, def);
}

static bool is_c_char_ptr_ty(const Type *t) {
    if (!t || t->kind != TY_PTR)
        return false;
    t = t->elem;
    if (t && t->kind == TY_CONST)
        t = t->elem;
    return t && t->kind == TY_PRIM && t->prim == P_C_CHAR;
}

static void append_args(Emit *e, const SirTerm *t, const HirDef *def,
                        bool foreign, Sb *out) {
    uint32_t i, n = lv_term_call_nargs(t);
    const Type *ft = def ? lv_def_type(def) : NULL;
    uint32_t np = (ft && ft->kind == TY_FN) ? ft->n : 0;
    bool variadic = ft && ft->kind == TY_FN && (ft->aux & FN_VARIADIC);

    for (i = 0; i < n; i++) {
        const SirOperand *a = lv_term_call_arg(t, i);
        const char *s;
        const Type *at = a ? lv_operand_ty(a) : NULL;

        if (i)
            sb_puts(out, ", ");
        s = emitx_operand(e, a);
        if (!s)
            s = "0";
        if (foreign && at && lv_ty_kind(at) == TY_STR) {
            bool to_c = false;

            if (i < np && ft && ft->kind == TY_FN && ft->kids)
                to_c = is_c_char_ptr_ty(ft->kids[i]);
            else if (variadic && i >= np)
                to_c = true;
            if (to_c)
                s = em_fmt(e, "(const char *)((%s).ptr)", s);
        }
        if (foreign && variadic && i >= np) {
            const char *cast = emit_variadic_promotion(at);

            if (cast)
                s = em_fmt(e, "(%s)(%s)", cast, s);
        }
        sb_puts(out, s);
    }
}

/* A projected place moved as a call argument leaves its old storage
   logically uninitialised. Clearing it after the by-value copy keeps a
   later scope-end drop from releasing the moved owner a second time. */
static void emit_moved_args_clear(Emit *e, const SirTerm *t) {
    uint32_t i, n = lv_term_call_nargs(t);

    for (i = 0; i < n; i++) {
        const SirOperand *a = lv_term_call_arg(t, i);
        const SirPlace *p;

        if (!a || lv_operand_kind(a) != SO_MOVE)
            continue;
        p = lv_operand_place(a);
        if (!p || !emitx_place_present(p) || lv_place_nproj(p) == 0)
            continue;
        {
            const char *ex = emitx_place(e, p);

            if (!ex || !ex[0])
                continue;
            cw_include(e->cw, "string.h", true);
            cw_printf(e->cw, CW_FUNCS,
                      "memset((void *)&(%s), 0, sizeof(%s));\n", ex, ex);
        }
    }
}

static void emit_call_result(Emit *e, const SirTerm *t, const char *expr) {
    const SirPlace *dst = lv_term_call_dest(t);
    const struct SirSig *sig = lv_call_sig(t);
    const Type *rt = sig ? sig->ret : NULL;
    bool is_void = false;

    if (e->mono && rt)
        rt = mono_ty(e->mono, rt);
    if (rt && rt->kind == TY_PRIM && rt->prim == P_VOID)
        is_void = true;
    if (!is_void && emitx_place_present(dst)) {
        const char *dp = emitx_place(e, dst);

        cw_printf(e->cw, CW_FUNCS, "%s = %s;\n", dp ? dp : "0", expr);
    } else {
        cw_printf(e->cw, CW_FUNCS, "(void)(%s);\n", expr);
    }
}

static bool call_direct_common(Emit *e, const SirTerm *t, const char *name,
                               const HirDef *def, bool note_foreign) {
    Sb call;
    char *text;
    bool ok;

    if (!e || !e->cw || !t || !name)
        return false;
    sb_init(&call);
    sb_puts(&call, name);
    sb_putc(&call, '(');
    append_args(e, t, def, note_foreign, &call);
    sb_putc(&call, ')');
    text = e->a ? arena_strndup(e->a, sb_str(&call), call.n)
                : NULL;
    if (!text) {
        sb_free(&call);
        return false;
    }
    sb_free(&call);
    emit_call_result(e, t, text);
    emit_moved_args_clear(e, t);
    if (note_foreign)
        sumry_note_foreign(e, name);
    else
        sumry_note_call(e, name);
    ok = true;
    return ok;
}

static bool core_type_is_void(const Type *t) {
    t = t ? ty_prune(t) : NULL;
    return !t || (t->kind == TY_PRIM && t->prim == P_VOID);
}

/* Prelude core.craft intrinsic methods: Result(T, E).ok and Option(T, E).ok_or. */
static bool emit_core_opt_res_method(Emit *e, const SirTerm *t,
                                     const HirDef *def) {
    const char *mname = def && def->name ? intern_str_any(def->name) : NULL;
    const SirPlace *dst;
    const char *dname = NULL, *dtname = NULL, *stname = NULL;
    const Type *dty = NULL, *sty = NULL;
    const char *a0 = NULL, *a1 = NULL;
    uint32_t nargs;
    bool is_ok;

    if (!mname)
        return false;
    is_ok = (strcmp(mname, "ok") == 0);
    if (!is_ok && strcmp(mname, "ok_or") != 0)
        return false;
    nargs = lv_term_call_nargs(t);
    if (nargs < (is_ok ? 1u : 2u))
        return false;
    dst = lv_term_call_dest(t);
    if (dst && emitx_place_present(dst)) {
        dname = emitx_place(e, dst);
        dty = emitx_place_type(e, dst);
        if (dty && e->mono)
            dty = mono_ty(e->mono, dty);
        if (dty) {
            dty = ty_prune(dty);
            dtname = em_type_name(e, dty);
        }
    }
    a0 = emitx_operand(e, lv_term_call_arg(t, 0));
    sty = lv_operand_ty(lv_term_call_arg(t, 0));
    if (sty && e->mono)
        sty = mono_ty(e->mono, sty);
    if (sty) {
        sty = ty_prune(sty);
        stname = em_type_name(e, sty);
    }
    if (!is_ok)
        a1 = emitx_operand(e, lv_term_call_arg(t, 1));
    if (dname && dtname && stname) {
        const Type *t_arg = (dty && dty->kind == TY_ADT && dty->n >= 1)
                                ? dty->kids[0] : NULL;
        bool t_void = core_type_is_void(t_arg);

        if (is_ok) {
            if (t_void) {
                cw_printf(e->cw, CW_FUNCS,
                          "{ %s _r = (%s); %s = ((%s){ .tag = (uint8_t)(_r.tag == 0 ? 1 : 0) }); }\n",
                          stname, a0 ? a0 : "0", dname, dtname);
            } else {
                cw_printf(e->cw, CW_FUNCS,
                          "{ %s _r = (%s); if (_r.tag == 0) { %s = ((%s){ .tag = 1, .payload = { .Some = _r.payload.Ok } }); } "
                          "else { %s = ((%s){ .tag = 0 }); } }\n",
                          stname, a0 ? a0 : "0", dname, dtname, dname, dtname);
            }
        } else {
            const Type *e_arg = (dty && dty->kind == TY_ADT && dty->n >= 2)
                                    ? dty->kids[1] : NULL;
            bool e_void = core_type_is_void(e_arg);

            cw_printf(e->cw, CW_FUNCS, "{ %s _o = (%s); if (_o.tag == 1) { ",
                      stname, a0 ? a0 : "0");
            if (t_void)
                cw_printf(e->cw, CW_FUNCS, "%s = ((%s){ .tag = 0 });", dname, dtname);
            else
                cw_printf(e->cw, CW_FUNCS, "%s = ((%s){ .tag = 0, .payload = { .Ok = _o.payload.Some } });",
                          dname, dtname);
            cw_printf(e->cw, CW_FUNCS, " } else { ");
            if (e_void)
                cw_printf(e->cw, CW_FUNCS, "%s = ((%s){ .tag = 1 });", dname, dtname);
            else
                cw_printf(e->cw, CW_FUNCS, "%s = ((%s){ .tag = 1, .payload = { .Err = (%s) } });",
                          dname, dtname, a1 ? a1 : "0");
            cw_printf(e->cw, CW_FUNCS, " } }\n");
        }
    }
    if (!e->suppress_call_goto && lv_term_call_target(t) != SIR_NONE)
        cw_printf(e->cw, CW_FUNCS, "goto %s;\n", emitx_block(e, lv_term_call_target(t)));
    return true;
}

bool emit_call_direct(Emit *e, const SirTerm *t) {
    const SirCallee *cal = lv_call_callee(t);
    const HirDef *def = lv_callee_def(cal);
    const char *name;

    if (!e || !e->cw || !t)
        return false;
    if (!def) {
        /* E.from_int(x): builtin plain-enum associated call (no HirDef,
           1 type argument naming the enum type, 1 integer argument). */
        if (lv_call_ntargs(t) == 1 && lv_call_nargs(t) == 1) {
            const Type *et = ty_prune(em_ty(e, lv_call_targ(t, 0)));
            const SirPlace *dest = lv_call_dest(t);
            const char *dst = dest ? emit_place_text(e, dest) : NULL;

            if (et && et->kind == TY_ADT && lv_ty_adt_decl(et) &&
                lv_def_kind(lv_ty_adt_decl(et)) == DK_ENUM && dst) {
                extern void intrin_conv_from_int(Emit *, const SirCall *, const char *);

                intrin_conv_from_int(e, (const SirCall *)t, dst);
                return !e->failed;
            }
        }
        return false;
    }
    if (foreign_def(def))
        return emit_call_foreign(e, t);
    if (def->unit && def->unit->provided && def->kind == DK_METHOD &&
        !lv_fn_body(def)) {
        extern bool intrin_float_method_emit(Emit *, const SirTerm *, const HirDef *);

        if (emit_core_opt_res_method(e, t, def))
            return true;
        if (def->unit->mod && def->unit->mod->rel &&
            strcmp(def->unit->mod->rel, "floats.craft") == 0)
            return intrin_float_method_emit(e, t, def);
        return intrin_int_method_emit(e, t, def);
    }
    if (def->kind == DK_REQ_OP) {
        const char *res = e->mono ? mono_reqcall(e->mono, e, (const SirCall *)t)
                                  : NULL;

        if (!res)
            return false;
        if (res[0] == '\0')
            return true;                /* mono_reqcall already emitted it */
        emit_call_result(e, t, res);
        return true;
    }
    if (e->mono && (lv_fn_needs_mono(def) || lv_call_ntargs(t) > 0)) {
        uint32_t n = lv_call_ntargs(t), i, nc = lv_call_ncargs(t);
        const Type **ta = NULL;
        const ConstTerm **ca = NULL;
        const Inst *in;

        if (n) {
            ta = e->a ? arena_alloc(e->a, n * sizeof *ta) : NULL;
            if (!ta)
                return false;
            for (i = 0; i < n; i++) {
                const Type *ta_i = lv_call_targ(t, i);

                /* Inside a generic body an inner call's type argument may be
                   one of the enclosing definition's parameters; substitute
                   the current instance before interning the inner one. */
                ta[i] = e->mono ? mono_ty(e->mono, ta_i) : ta_i;
            }
        }
        if (nc) {
            ca = e->a ? arena_alloc(e->a, nc * sizeof *ca) : NULL;
            if (!ca)
                return false;
            for (i = 0; i < nc; i++) {
                const ConstTerm *c = lv_call_carg(t, i);

                ca[i] = e->mono ? mono_cterm(e->mono, c) : c;
                if (!ca[i] && e->tc)
                    ca[i] = cterm_val(e->tc, 0);
            }
        }
        in = mono_request(e->mono, def, ta, n, ca, nc);
        name = in ? name_inst(e, in) : name_def(e, def);
    } else {
        name = name_def(e, def);
    }
    if (!name || !*name)
        return false;
    if (def->unit != e->hu)
        (void)emit_import_proto(e, def);
    return call_direct_common(e, t, name, def, false);
}

bool emit_call_indirect(Emit *e, const SirTerm *t) {
    const SirOperand *fnval = lv_call_fnval(t);
    const char *fe;
    Sb call;
    char *text;
    const Type *ft;

    if (!e || !e->cw || !t || !fnval)
        return false;
    ft = lv_operand_ty(fnval);
    if (ft && e->mono)
        ft = mono_ty(e->mono, ft);
    if (ft && (ft->kind == TY_REF || ft->kind == TY_MUT ||
               ft->kind == TY_OWN || ft->kind == TY_GC) &&
        ft->elem && ft->elem->kind == TY_FN) {
        fe = emitx_operand(e, fnval);
        sb_init(&call);
        sb_printf(&call, "((%s).fn)((%s).env", fe ? fe : "0", fe ? fe : "0");
        if (lv_term_call_nargs(t) > 0) {
            sb_puts(&call, ", ");
            append_args(e, t, NULL, false, &call);
        }
        sb_putc(&call, ')');
        text = e->a ? arena_strndup(e->a, sb_str(&call), call.n) : NULL;
        sb_free(&call);
        if (!text)
            return false;
        emit_call_result(e, t, text);
        emit_moved_args_clear(e, t);
        return true;
    }
    if (ft && (ft->kind == TY_OWN || ft->kind == TY_GC) &&
        ft->elem && ft->elem->kind == TY_FN) {
        cw_printf(e->cw, CW_FUNCS,
                  "/* E600-slice: owned/gc closure call not lowered yet */\n");
        return false;
    }
    fe = emitx_operand(e, fnval);
    sb_init(&call);
    sb_putc(&call, '(');
    sb_puts(&call, fe ? fe : "0");
    sb_putc(&call, ')');
    sb_putc(&call, '(');
    append_args(e, t, NULL, false, &call);
    sb_putc(&call, ')');
    text = e->a ? arena_strndup(e->a, sb_str(&call), call.n) : NULL;
    sb_free(&call);
    if (!text)
        return false;
    emit_call_result(e, t, text);
    emit_moved_args_clear(e, t);
    return true;
}

bool emit_call_foreign(Emit *e, const SirTerm *t) {
    const SirCallee *cal = lv_call_callee(t);
    const HirDef *def = lv_callee_def(cal);
    const char *name;

    if (!e || !e->cw || !t || !def)
        return false;
    name = foreign_cname(e, def);
    if (!name || !*name)
        return false;
    if (!emit_foreign_proto(e, t, def))
        return false;
    return call_direct_common(e, t, name, def, true);
}

bool emit_call_intrinsic(Emit *e, const SirTerm *t) {
    uint16_t id;

    if (!e || !e->cw || !t)
        return false;
    extern void intrin_alloc_box(Emit *, const SirCall *, const char *);
    extern void intrin_alloc_box_zeroed(Emit *, const SirCall *, const char *);
    extern void intrin_alloc_try_box(Emit *, const SirCall *, const char *);
    extern void intrin_alloc_try_box_zeroed(Emit *, const SirCall *, const char *);
    extern void intrin_alloc_free(Emit *, const SirCall *, const char *);
    extern void intrin_alloc_unbox(Emit *, const SirCall *, const char *);
    extern void intrin_gc_new(Emit *, const SirCall *, const char *);
    extern void intrin_gc_zeroed(Emit *, const SirCall *, const char *);
    extern void intrin_gc_try_new(Emit *, const SirCall *, const char *);
    extern void intrin_gc_from_box(Emit *, const SirCall *, const char *);
    extern void intrin_mem_swap(Emit *, const SirCall *, const char *);
    extern void intrin_mem_replace(Emit *, const SirCall *, const char *);
    extern void intrin_mem_take(Emit *, const SirCall *, const char *);
    extern void intrin_mem_volatile_read(Emit *, const SirCall *, const char *);
    extern void intrin_mem_volatile_write(Emit *, const SirCall *, const char *);
    extern void intrin_mem_get_unchecked(Emit *, const SirCall *, const char *);
    extern void intrin_mem_get_unchecked_mut(Emit *, const SirCall *, const char *);
    extern void intrin_mem_raw_ptr(Emit *, const SirCall *, const char *);
    extern void intrin_setjmp_emit(Emit *, const SirCall *, const char *);
    extern void intrin_longjmp_emit(Emit *, const SirCall *, const char *);
    extern void intrin_asm_emit(Emit *, const SirCall *, const char *);
    extern void intrin_vec_method_emit(Emit *, const SirCall *, const char *);
    extern void intrin_vec_load_unchecked_emit(Emit *, const SirCall *, const char *);
    extern void intrin_vec_store_unchecked_emit(Emit *, const SirCall *, const char *);
    extern void intrin_num_parse_int(Emit *, const SirCall *, const char *);
    extern void intrin_num_parse_int_radix(Emit *, const SirCall *, const char *);
    extern void intrin_num_try_f2i(Emit *, const SirCall *, const char *);
    extern void intrin_num_sat_f2i(Emit *, const SirCall *, const char *);
    const char *dst = emitx_place_present(lv_term_call_dest(t))
                    ? emitx_place(e, lv_term_call_dest(t)) : NULL;

    id = lv_call_intrinsic(t);
    switch (id) {
    case IN_UNREACHABLE:
        emitx_trap_unreachable(e, lv_origin_pos(lv_term_origin(t)));
        return true;
    case IN_TRAP:
        if (lv_term_call_nargs(t) > 0)
            emitx_trap_explicit(e, lv_origin_pos(lv_term_origin(t)),
                                lv_term_call_arg(t, 0));
        else
            emitx_trap_unreachable(e, lv_origin_pos(lv_term_origin(t)));
        return true;
    case IN_BOX:             intrin_alloc_box(e, t, dst); return true;
    case IN_BOX_ZEROED:      intrin_alloc_box_zeroed(e, t, dst); return true;
    case IN_TRY_BOX:         intrin_alloc_try_box(e, t, dst); return true;
    case IN_TRY_BOX_ZEROED:  intrin_alloc_try_box_zeroed(e, t, dst); return true;
    case IN_UNBOX:           intrin_alloc_unbox(e, t, dst); return true;
    case IN_GC_NEW:          intrin_gc_new(e, t, dst); return true;
    case IN_GC_ZEROED:       intrin_gc_zeroed(e, t, dst); return true;
    case IN_GC_TRY_NEW:      intrin_gc_try_new(e, t, dst); return true;
    case IN_GC_FROM_BOX:     intrin_gc_from_box(e, t, dst); return true;
    case IN_SWAP:            intrin_mem_swap(e, t, dst); return true;
    case IN_REPLACE:         intrin_mem_replace(e, t, dst); return true;
    case IN_TAKE:            intrin_mem_take(e, t, dst); return true;
    case IN_VOLATILE_READ:   intrin_mem_volatile_read(e, t, dst); return true;
    case IN_VOLATILE_WRITE:  intrin_mem_volatile_write(e, t, dst); return true;
    case IN_GET_UNCHECKED:   intrin_mem_get_unchecked(e, t, dst); return true;
    case IN_GET_UNCHECKED_MUT: intrin_mem_get_unchecked_mut(e, t, dst); return true;
    case IN_RAW_PTR:         intrin_mem_raw_ptr(e, t, dst); return true;
    case IN_SETJMP:          sumry_note_cap(e, CAP_C_SETJMP); intrin_setjmp_emit(e, t, dst); return true;
    case IN_LONGJMP:         sumry_note_cap(e, CAP_C_SETJMP); intrin_longjmp_emit(e, t, dst); return true;
    case IN_ASM:             intrin_asm_emit(e, t, dst); return true;
    case IN_VEC_METHOD:      intrin_vec_method_emit(e, t, dst); return true;
    case IN_VEC_LOAD_UNCHECKED: intrin_vec_load_unchecked_emit(e, t, dst); return true;
    case IN_VEC_STORE_UNCHECKED: intrin_vec_store_unchecked_emit(e, t, dst); return true;
    case IN_NUM_PARSE_INT:       intrin_num_parse_int(e, t, dst); return true;
    case IN_NUM_PARSE_INT_RADIX: intrin_num_parse_int_radix(e, t, dst); return true;
    case IN_NUM_TRY_F2I:         intrin_num_try_f2i(e, t, dst); return true;
    case IN_NUM_SAT_F2I:         intrin_num_sat_f2i(e, t, dst); return true;
    case IN_FREE: {
        intrin_alloc_free(e, t, dst);
        return true;
    }
    case IN_DROP: {
        if (lv_term_call_nargs(t) > 0) {
            const SirOperand *a = lv_term_call_arg(t, 0);
            const Type *ty = lv_operand_ty(a);
            const char *ex;

            if (!ty && lv_operand_place(a))
                ty = emitx_place_type(e, lv_operand_place(a));
            ex = emitx_operand(e, a);
            if (ty && emitx_place_present(lv_operand_place(a))) {
                emit_drop(e, (Type *)ty, ex ? ex : "0");
                return true;
            }
        }
        return true;
    }
    default: {
        IntrinEmitFn reg = intrin_get_emit(id);

        if (reg) {
            reg(e, t, dst);
            return true;
        }
        cw_printf(e->cw, CW_FUNCS,
                  "/* E600-slice: SIR intrinsic %u not lowered here */\n",
                  (unsigned)id);
        return false;
    }
    }
}

static bool emit_term_call_common(Emit *e, const SirTerm *t, bool with_goto) {
    const SirCallee *cal;
    uint8_t kind;
    bool diverging;
    bool ok;
    SirBlock target;
    bool saved_goto;

    if (!e || !e->cw || !t)
        return false;
    cw_line(e->cw, CW_FUNCS, lv_origin_pos(lv_term_origin(t)));
    saved_goto = e->suppress_call_goto;
    if (!with_goto)
        e->suppress_call_goto = true;
    cal = lv_term_call_callee(t);
    kind = lv_callee_kind(cal);
    if (kind == CL_FN) {
        const HirDef *def = lv_callee_def(cal);

        if (def && foreign_def(def))
            ok = emit_call_foreign(e, t);
        else
            ok = emit_call_direct(e, t);
    } else if (kind == CL_INDIRECT) {
        ok = emit_call_indirect(e, t);
    } else if (kind == CL_INTRINSIC) {
        ok = emit_call_intrinsic(e, t);
    } else {
        ok = false;
    }
    e->suppress_call_goto = saved_goto;
    if (!ok)
        return false;
    target = lv_term_call_target(t);
    diverging = target == SIR_NONE || lv_callee_diverges(cal);
    if (with_goto && !diverging && target != SIR_NONE) {
        const char *lbl = emitx_block(e, target);

        cw_printf(e->cw, CW_FUNCS, "goto %s;\n", lbl ? lbl : "sc_bb0");
    } else if (diverging) {
        uint16_t iid = kind == CL_INTRINSIC ? lv_call_intrinsic(t) : 0;

        if (kind == CL_INTRINSIC &&
            (iid == IN_TRAP || iid == IN_UNREACHABLE || iid == IN_LONGJMP))
            return true;
        emitx_trap_unreachable(e, lv_origin_pos(lv_term_origin(t)));
    }
    return true;
}

bool emit_term_call(Emit *e, const SirTerm *t) {
    return emit_term_call_common(e, t, true);
}

bool emit_term_call_nogoto(Emit *e, const SirTerm *t) {
    return emit_term_call_common(e, t, false);
}

/* A local helper used by emit_call_direct for the protocol call result
   expression: emit it as an assignment to dest when one is present. */
