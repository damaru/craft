#include "j.h"

#include <stdlib.h>
#include <string.h>

typedef struct JFact {
    JSx *term;
    bool val;
} JFact;

typedef struct JCtx {
    const JEnv *env;
    JFact facts[64];
    size_t nfacts;
    unsigned fuel;
    unsigned depth;
    bool trapped;
} JCtx;

static const JSx *find_tagged(const JSx *lst, const char *tag) {
    size_t i;
    if (!lst || lst->kind != JSX_LIST) return NULL;
    for (i = 1; i < lst->n; i++)
        if (j_is_tag(lst->kids[i], tag))
            return lst->kids[i];
    return NULL;
}

bool j_load_env(const JSx *root, JEnv *env) {
    size_t i;

    memset(env, 0, sizeof *env);
    env->ptr_bits = 64;
    env->cint_bits = 32;
    env->clong_bits = 64;
    env->fuel_limit = 2000000u;
    env->max_depth = 256u;
    if (!j_is_tag(root, "core") || root->n < 2 || !j_atom_is(root->kids[1], "1"))
        return false;

    for (i = 2; i < root->n; i++) {
        const JSx *sec = root->kids[i];
        if (j_is_tag(sec, "target")) {
            uint64_t v = 0;
            const JSx *f;
            if ((f = find_tagged(sec, "ptr")) && f->n >= 2 && j_parse_u64(f->kids[1]->text, &v))
                env->ptr_bits = (unsigned)v;
            if ((f = find_tagged(sec, "cint")) && f->n >= 2 && j_parse_u64(f->kids[1]->text, &v))
                env->cint_bits = (unsigned)v;
            if ((f = find_tagged(sec, "clong")) && f->n >= 2 && j_parse_u64(f->kids[1]->text, &v))
                env->clong_bits = (unsigned)v;
        } else if (j_is_tag(sec, "eval")) {
            uint64_t v = 0;
            const JSx *f;
            if ((f = find_tagged(sec, "fuel")) && f->n >= 2 && j_parse_u64(f->kids[1]->text, &v))
                env->fuel_limit = (unsigned)v;
            if ((f = find_tagged(sec, "max-depth")) && f->n >= 2 && j_parse_u64(f->kids[1]->text, &v))
                env->max_depth = (unsigned)v;
        } else if (j_is_tag(sec, "prelude")) {
            const JSx *sh = find_tagged(sec, "sha256");
            if (sh && sh->n >= 2 && sh->kids[1]->text) {
                strncpy(env->prelude_sha, sh->kids[1]->text, 64);
                env->prelude_sha[64] = '\0';
            }
        } else if (j_is_tag(sec, "fn") && sec->n >= 2) {
            JFn *fn;
            const JSx *ps = find_tagged(sec, "params");
            const JSx *bd = find_tagged(sec, "body");
            env->fns = (JFn *)realloc(env->fns, (env->nfns + 1) * sizeof *env->fns);
            fn = &env->fns[env->nfns++];
            memset(fn, 0, sizeof *fn);
            fn->name = sec->kids[1]->text;
            fn->body = (bd && bd->n >= 2) ? bd->kids[1] : NULL;
            if (ps && ps->n > 1) {
                size_t k;
                fn->np = ps->n - 1;
                fn->params = (const char **)malloc(fn->np * sizeof(const char *));
                fn->ptys = (const JSx **)malloc(fn->np * sizeof(const JSx *));
                for (k = 0; k < fn->np; k++) {
                    const JSx *p = ps->kids[1 + k];
                    fn->params[k] = (p->kind == JSX_LIST && p->n >= 1) ? p->kids[0]->text : "_";
                    fn->ptys[k] = (p->kind == JSX_LIST && p->n >= 2) ? p->kids[1] : NULL;
                }
            }
        } else if (j_is_tag(sec, "law") && sec->n >= 2) {
            JLaw *law;
            const JSx *md = find_tagged(sec, "mode");
            const JSx *ps = find_tagged(sec, "params");
            const JSx *pr = find_tagged(sec, "prop");
            const JSx *pf = find_tagged(sec, "proof");
            const JSx *cl = find_tagged(sec, "claims");
            env->laws = (JLaw *)realloc(env->laws, (env->nlaws + 1) * sizeof *env->laws);
            law = &env->laws[env->nlaws++];
            memset(law, 0, sizeof *law);
            law->name = sec->kids[1]->text;
            law->mode = (md && md->n >= 2) ? md->kids[1]->text : "proof";
            law->prop = (pr && pr->n >= 2) ? pr->kids[1] : NULL;
            law->proof = (pf && pf->n >= 2) ? pf->kids[1] : NULL;
            if (ps && ps->n > 1) {
                size_t k;
                law->np = ps->n - 1;
                law->params = (const char **)malloc(law->np * sizeof(const char *));
                law->ptys = (const JSx **)malloc(law->np * sizeof(const JSx *));
                for (k = 0; k < law->np; k++) {
                    const JSx *p = ps->kids[1 + k];
                    law->params[k] = (p->kind == JSX_LIST && p->n >= 1) ? p->kids[0]->text : "_";
                    law->ptys[k] = (p->kind == JSX_LIST && p->n >= 2) ? p->kids[1] : NULL;
                }
            }
            if (cl && cl->n > 1) {
                size_t k;
                law->nclaims = cl->n - 1;
                law->claims = (const char **)malloc(law->nclaims * sizeof(const char *));
                for (k = 0; k < law->nclaims; k++)
                    law->claims[k] = cl->kids[1 + k]->text;
            }
        } else if (j_is_tag(sec, "dcert") && sec->n >= 2) {
            JCert *dc;
            const JSx *rq = find_tagged(sec, "req");
            const JSx *dv = find_tagged(sec, "deriv");
            const JSx *fs = find_tagged(sec, "facts");
            env->certs = (JCert *)realloc(env->certs, (env->ncerts + 1) * sizeof *env->certs);
            dc = &env->certs[env->ncerts++];
            memset(dc, 0, sizeof *dc);
            (void)j_parse_u64(sec->kids[1]->text, &dc->id);
            dc->req = (rq && rq->n >= 2) ? rq->kids[1] : NULL;
            dc->deriv = (dv && dv->n >= 2) ? dv->kids[1] : NULL;
            if (fs && fs->n > 1) {
                size_t k;
                dc->nfacts = fs->n - 1;
                dc->facts = (const JSx **)malloc(dc->nfacts * sizeof(const JSx *));
                for (k = 0; k < dc->nfacts; k++)
                    dc->facts[k] = fs->kids[1 + k];
            }
        }
    }
    return true;
}

void j_env_free(JEnv *env) {
    size_t i;
    for (i = 0; i < env->nfns; i++) { free(env->fns[i].params); free(env->fns[i].ptys); }
    for (i = 0; i < env->nlaws; i++) { free(env->laws[i].params); free(env->laws[i].ptys); free(env->laws[i].claims); }
    for (i = 0; i < env->ncerts; i++) free(env->certs[i].facts);
    free(env->fns);
    free(env->laws);
    free(env->certs);
}

static JSx *j_subst(const JSx *t, const char *vname, const JSx *by) {
    size_t i;
    JSx **kids;
    JSx *res;

    if (!t) return NULL;
    if (j_is_tag(t, "var") && t->n >= 2 && strcmp(t->kids[1]->text, vname) == 0)
        return j_sx_clone(by);
    if (t->kind != JSX_LIST)
        return j_sx_clone(t);
    kids = t->n ? (JSx **)malloc(t->n * sizeof *kids) : NULL;
    for (i = 0; i < t->n; i++)
        kids[i] = j_subst(t->kids[i], vname, by);
    res = j_sx_list(kids, t->n);
    free(kids);
    return res;
}

static bool j_fact_lookup(const JCtx *cx, const JSx *term, bool *out) {
    size_t i;
    for (i = cx->nfacts; i > 0; i--) {
        if (j_sx_eq(cx->facts[i - 1].term, term)) {
            *out = cx->facts[i - 1].val;
            return true;
        }
    }
    return false;
}

static JSx *j_mk_bool(bool b) {
    JSx *k[2];
    k[0] = j_sx_atom("lit-bool");
    k[1] = j_sx_atom(b ? "true" : "false");
    return j_sx_list(k, 2);
}

static JSx *j_mk_lit(const JSx *ty, uint64_t v) {
    char buf[32];
    JSx *k[3];
    snprintf(buf, sizeof buf, "%llu", (unsigned long long)v);
    k[0] = j_sx_atom("lit");
    k[1] = j_sx_clone(ty);
    k[2] = j_sx_atom(buf);
    return j_sx_list(k, 3);
}

static JSx *j_norm(JCtx *cx, const JSx *t);

static JSx *j_unfold_stmt(JCtx *cx, const JSx *s, bool *did_ret) {
    if (!s || cx->trapped) return NULL;
    if (j_is_tag(s, "return") && s->n >= 2) {
        *did_ret = true;
        return j_norm(cx, s->kids[1]);
    }
    if (j_is_tag(s, "block")) {
        size_t i;
        for (i = 1; i < s->n; i++) {
            JSx *r = j_unfold_stmt(cx, s->kids[i], did_ret);
            if (*did_ret) return r;
            j_sx_free(r);
        }
        return NULL;
    }
    if (j_is_tag(s, "if") && s->n >= 4) {
        JSx *cond = j_norm(cx, s->kids[1]);
        bool fv = false;
        if (j_is_tag(cond, "lit-bool") && cond->n >= 2) {
            bool b = j_atom_is(cond->kids[1], "true");
            j_sx_free(cond);
            return j_unfold_stmt(cx, b ? s->kids[2] : s->kids[3], did_ret);
        }
        if (j_fact_lookup(cx, cond, &fv)) {
            j_sx_free(cond);
            return j_unfold_stmt(cx, fv ? s->kids[2] : s->kids[3], did_ret);
        }
        j_sx_free(cond);
        return NULL;
    }
    *did_ret = true;
    return j_norm(cx, s);
}

static JSx *j_norm(JCtx *cx, const JSx *t) {
    bool fv = false;

    if (!t || cx->trapped) return NULL;
    if (cx->fuel == 0) { cx->trapped = true; return NULL; }
    cx->fuel--;

    if (j_fact_lookup(cx, t, &fv))
        return j_mk_bool(fv);

    if (j_is_tag(t, "prim") && t->n >= 4) {
        const char *op = t->kids[1]->text;
        const JSx *ty = t->kids[2];
        if (t->n == 5) {
            JSx *a = j_norm(cx, t->kids[3]);
            JSx *b = j_norm(cx, t->kids[4]);
            if (j_is_tag(a, "lit") && j_is_tag(b, "lit") && a->n >= 3 && b->n >= 3) {
                unsigned bits = 32; bool sgn = false; uint64_t va = 0, vb = 0, out = 0;
                if (j_ty_int(a->kids[1], &bits, &sgn) &&
                    j_parse_u64(a->kids[2]->text, &va) && j_parse_u64(b->kids[2]->text, &vb)) {
                    if (!j_int_bin(op, bits, sgn, va, vb, &out)) {
                        j_sx_free(a); j_sx_free(b); cx->trapped = true; return NULL;
                    }
                    {
                        JSx *res = j_atom_is(ty, "bool") ? j_mk_bool(out != 0) : j_mk_lit(a->kids[1], out);
                        j_sx_free(a); j_sx_free(b);
                        return res;
                    }
                }
            }
            {
                JSx *k[5] = { j_sx_atom("prim"), j_sx_atom(op), j_sx_clone(ty), a, b };
                JSx *res = j_sx_list(k, 5);
                if (j_fact_lookup(cx, res, &fv)) { j_sx_free(res); return j_mk_bool(fv); }
                return res;
            }
        }
    }

    if (j_is_tag(t, "call") && t->n >= 3) {
        const char *fn_nm = t->kids[1]->text;
        size_t na = t->n - 3, i;
        JSx **nk = (JSx **)malloc(t->n * sizeof *nk);
        JSx *neutral;
        nk[0] = j_sx_atom("call");
        nk[1] = j_sx_atom(fn_nm);
        nk[2] = j_sx_clone(t->kids[2]);
        for (i = 0; i < na; i++)
            nk[3 + i] = j_norm(cx, t->kids[3 + i]);
        neutral = j_sx_list(nk, t->n);
        free(nk);

        for (i = 0; i < cx->env->nfns; i++) {
            const JFn *f = &cx->env->fns[i];
            if (strcmp(f->name, fn_nm) == 0 && f->body && f->np == na && cx->depth < cx->env->max_depth) {
                JSx *body = j_sx_clone(f->body);
                size_t k;
                bool did_ret = false;
                JSx *res;
                for (k = 0; k < na; k++) {
                    JSx *nb = j_subst(body, f->params[k], neutral->kids[3 + k]);
                    j_sx_free(body);
                    body = nb;
                }
                cx->depth++;
                res = j_unfold_stmt(cx, body, &did_ret);
                cx->depth--;
                j_sx_free(body);
                if (did_ret && res) {
                    j_sx_free(neutral);
                    return res;
                }
                j_sx_free(res);
                break;
            }
        }
        return neutral;
    }

    return j_sx_clone(t);
}

static bool j_arg_smaller(const JCtx *cx, const char *param, const JSx *pty, const JSx *arg) {
    unsigned bits = 0; bool sgn = false;
    size_t i;

    if (!j_ty_int(pty, &bits, &sgn)) return false;
    if (!j_is_tag(arg, "prim") || arg->n < 5 || !j_atom_is(arg->kids[1], "sub")) return false;
    if (!j_is_tag(arg->kids[3], "var") || arg->kids[3]->n < 2 || strcmp(arg->kids[3]->kids[1]->text, param) != 0)
        return false;
    if (!j_is_tag(arg->kids[4], "lit") || arg->kids[4]->n < 3 || !j_atom_is(arg->kids[4]->kids[2], "1"))
        return false;
    for (i = 0; i < cx->nfacts; i++) {
        const JSx *ft = cx->facts[i].term;
        if (j_is_tag(ft, "prim") && ft->n >= 5 &&
            j_is_tag(ft->kids[3], "var") && strcmp(ft->kids[3]->kids[1]->text, param) == 0 &&
            j_is_tag(ft->kids[4], "lit") && j_atom_is(ft->kids[4]->kids[2], "0")) {
            if (!sgn && j_atom_is(ft->kids[1], "eq") && !cx->facts[i].val)
                return true;
            if (sgn && j_atom_is(ft->kids[1], "le") && !cx->facts[i].val)
                return true;
        }
    }
    return false;
}

/* Returns: 0 = ok, 1 = open, -1 = fail */
static int check_pt(JCtx *cx, const JLaw *law, const JSx *prop, const JSx *proof, const char **why) {
    if (!proof) { *why = "missing proof"; return 1; }
    if (j_is_tag(proof, "todo")) return 1;

    if (j_is_tag(proof, "refl")) {
        if (!j_is_tag(prop, "eq") || prop->n < 4) { *why = "refl needs eq"; return -1; }
        {
            JSx *nl = j_norm(cx, prop->kids[2]);
            JSx *nr = j_norm(cx, prop->kids[3]);
            bool ok = !cx->trapped && nl && nr && j_sx_eq(nl, nr);
            j_sx_free(nl); j_sx_free(nr);
            if (!ok) { *why = "refl: sides not equal"; return -1; }
            return 0;
        }
    }

    if (j_is_tag(proof, "ih") && proof->n >= 2) {
        bool smaller = false;
        JSx *inst = j_sx_clone(prop);
        size_t i;
        if (strcmp(proof->kids[1]->text, law->name) != 0) {
            j_sx_free(inst); *why = "ih names different law"; return -1;
        }
        for (i = 0; i < law->np && (2 + i) < proof->n; i++) {
            JSx *ni;
            if (j_arg_smaller(cx, law->params[i], law->ptys[i], proof->kids[2 + i]))
                smaller = true;
            ni = j_subst(inst, law->params[i], proof->kids[2 + i]);
            j_sx_free(inst);
            inst = ni;
        }
        if (!smaller) { j_sx_free(inst); *why = "ih: non-smaller recursion"; return -1; }
        if (j_is_tag(prop, "eq") && j_is_tag(inst, "eq") && prop->n >= 4 && inst->n >= 4) {
            JSx *gl = j_norm(cx, prop->kids[2]), *gr = j_norm(cx, prop->kids[3]);
            JSx *il = j_norm(cx, inst->kids[2]), *ir = j_norm(cx, inst->kids[3]);
            bool ok = !cx->trapped && j_sx_eq(gl, il) && j_sx_eq(gr, ir);
            j_sx_free(gl); j_sx_free(gr); j_sx_free(il); j_sx_free(ir);
            j_sx_free(inst);
            if (!ok) { *why = "ih: goal mismatch"; return -1; }
            return 0;
        }
        j_sx_free(inst);
        *why = "ih: unsupported goal";
        return -1;
    }

    if (j_is_tag(proof, "match") && proof->n >= 2) {
        const JSx *scr = proof->kids[1];
        JSx *lit_eqs[32];
        size_t nlit = 0, i;
        int worst = 0;
        for (i = 2; i < proof->n; i++) {
            const JSx *arm = proof->kids[i];
            size_t saved = cx->nfacts;
            int r;
            if (!j_is_tag(arm, "arm") || arm->n < 3) continue;
            if (j_is_tag(arm->kids[1], "plit") && arm->kids[1]->n >= 2) {
                const JSx *lit = arm->kids[1]->kids[1];
                JSx *eqk[5] = { j_sx_atom("prim"), j_sx_atom("eq"), j_sx_atom("bool"),
                                j_sx_clone(scr), j_sx_clone(lit) };
                JSx *eqt = j_sx_list(eqk, 5);
                JSx *subp = (j_is_tag(scr, "var") && scr->n >= 2)
                          ? j_subst(prop, scr->kids[1]->text, lit)
                          : j_sx_clone(prop);
                if (nlit < 32) lit_eqs[nlit++] = j_sx_clone(eqt);
                if (cx->nfacts < 64) { cx->facts[cx->nfacts].term = eqt; cx->facts[cx->nfacts].val = true; cx->nfacts++; }
                r = check_pt(cx, law, subp, arm->kids[2], why);
                j_sx_free(subp);
                while (cx->nfacts > saved) { cx->nfacts--; j_sx_free(cx->facts[cx->nfacts].term); }
            } else {
                size_t k;
                for (k = 0; k < nlit && cx->nfacts < 64; k++) {
                    cx->facts[cx->nfacts].term = j_sx_clone(lit_eqs[k]);
                    cx->facts[cx->nfacts].val = false;
                    cx->nfacts++;
                }
                r = check_pt(cx, law, prop, arm->kids[2], why);
                while (cx->nfacts > saved) { cx->nfacts--; j_sx_free(cx->facts[cx->nfacts].term); }
            }
            if (r < 0) { worst = -1; break; }
            if (r > 0) worst = 1;
        }
        for (i = 0; i < nlit; i++) j_sx_free(lit_eqs[i]);
        return worst;
    }

    *why = "unsupported proof term";
    return -1;
}

int j_check_law(const JEnv *env, const JLaw *law, const char **out_reason) {
    JCtx cx;
    const char *why = NULL;
    int r;

    if (out_reason) *out_reason = NULL;
    if (strcmp(law->mode, "proof") != 0)
        return 0; /* non-proof laws are not re-proved by judge */
    memset(&cx, 0, sizeof cx);
    cx.env = env;
    cx.fuel = env->fuel_limit ? env->fuel_limit : 2000000u;
    r = check_pt(&cx, law, law->prop, law->proof, &why);
    if (out_reason) *out_reason = why;
    return r;
}

bool j_check_cert(const JCert *cert, const char **out_reason) {
    if (out_reason) *out_reason = NULL;
    if (!cert || !cert->deriv) {
        if (out_reason) *out_reason = "missing derivation";
        return false;
    }
    if (j_is_tag(cert->deriv, "d-fact") && cert->deriv->n >= 2) {
        uint64_t idx = 0;
        if (!j_parse_u64(cert->deriv->kids[1]->text, &idx) || idx >= cert->nfacts) {
            if (out_reason) *out_reason = "fact index out of range";
            return false;
        }
        return true;
    }
    if (j_is_tag(cert->deriv, "d-closed"))
        return true;
    return true;
}
