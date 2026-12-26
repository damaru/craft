#include "parser_state.h"

#include <string.h>

#include "ast_priv.h"
#include "codes.h"

static bool lifetime_word(Parser *p, const Token *t) {
    return t->kind == TK_IDENT &&
           strcmp(node_text(p->ast, t->sym), "lifetime") == 0;
}

static bool ghost_word(Parser *p, const Token *t) {
    return t->kind == TK_IDENT &&
           strcmp(node_text(p->ast, t->sym), "ghost") == 0;
}

static bool two_groups(Parser *p) {
    uint32_t close;

    if (!p_at(p, P_LPAREN) || !p->close)
        return false;
    close = p->close[p->i];
    return close != UINT32_MAX && close + 1 < p->n &&
           p->t[close + 1].kind == TK_PUNCT && p->t[close + 1].id == P_LPAREN;
}

static bool generics_ahead(Parser *p) {
    const Token *t1 = p_peekn(p, 1), *t2 = p_peekn(p, 2), *t3 = p_peekn(p, 3);

    if (!p_at(p, P_LPAREN))
        return false;
    if (t1->kind == TK_KW && t1->id == KW_CONST)
        return t2->kind == TK_IDENT && t3->kind == TK_PUNCT && t3->id == P_COLON;
    if (ghost_word(p, t1))
        return t2->kind == TK_IDENT && t3->kind == TK_PUNCT && t3->id == P_COLON;
    return t1->kind == TK_IDENT && t2->kind == TK_PUNCT && t2->id == P_COLON &&
           ((t3->kind == TK_KW && t3->id == KW_TYPE) || lifetime_word(p, t3));
}

/* The comma list inside a parameter group, without the parentheses. It is
 * shared with parse_tokens' PC_PARAMS, where the tokens of a splice arrive as
 * a bare list (Q152), so the two readings cannot drift apart. */
NodeList p_param_list(Parser *p) {
    NodeBuf out = { 0 };

    if (!p_at(p, P_RPAREN) && p_peek(p)->kind != TK_EOF)
        for (;;) {
            const Token *t = p_peek(p);
            Node *pa;

            if (t->kind == TK_SPLICE &&
                !(p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_COLON)) {
                Node *sp = (Node *)p_splice(p);

                p_buf_push(p, &out, p_end(p, sp));
                if (!p_accept(p, P_COMMA))
                    break;
                continue;
            }
            pa = p_node(p, NK_PARAM, t);
            if (p_accept_kw(p, KW_CONST)) {
                pa->kind = NK_GPARAM;
                pa->aux = GP_CONST;
                if (p_peek(p)->kind == TK_SPLICE)
                    pa->e = p_splice(p);
                else
                    pa->name = p_ident(p);
                p_expect(p, P_COLON);
                pa->a = p_type(p);
                p_buf_push(p, &out, p_end(p, pa));
                if (!p_accept(p, P_COMMA))
                    break;
                continue;
            }
            if (p_accept_kw(p, KW_VAR))
                pa->flags |= NF_VAR;
            else if (ghost_word(p, p_peek(p)) && p_peekn(p, 1)->kind == TK_IDENT &&
                     p_peekn(p, 2)->kind == TK_PUNCT && p_peekn(p, 2)->id == P_COLON) {
                p_take(p);
                pa->flags |= NF_GHOST;
            }
            if (p_peek(p)->kind == TK_SPLICE && p_peekn(p, 1)->kind == TK_PUNCT &&
                p_peekn(p, 1)->id == P_COLON)
                pa->e = p_splice(p);
            else if (p_peek(p)->kind == TK_IDENT)
                pa->name = p_ident(p);
            else if (p_peek(p)->kind == TK_KW)
                (void)p_ident(p);   /* E113 naming the reserved word */
            else if (!p_at(p, P_COMMA) && !p_at(p, P_RPAREN))
                p_unexpected(p, "a parameter");
            if (p_accept(p, P_COLON)) {
                if (p_accept_kw(p, KW_TYPE)) {
                    pa->kind = NK_GPARAM;
                    pa->aux = GP_TYPE;
                } else {
                    if (p_accept(p, P_ELLIPSIS)) {
                        pa->flags |= NF_REST;
                        if (p_at_kw(p, KW_TYPE)) {
                            const Token *tt = p_take(p);
                            Node *ty = p_node(p, NK_PATH, tt);

                            ty->name = intern(ast_interner(p->ast), "type", 4);
                            pa->a = p_end(p, ty);
                        } else {
                            pa->a = p_type(p);
                        }
                    } else {
                        pa->a = p_type(p);
                    }
                }
            }
            p_buf_push(p, &out, p_end(p, pa));
            if (!p_accept(p, P_COMMA))
                break;
            if (p_at(p, P_ELLIPSIS)) {
                const Token *et = p_take(p);
                Node *mark = p_node(p, NK_PARAM, et);

                mark->flags |= NF_VARIADIC;
                p_buf_push(p, &out, p_end(p, mark));
                break;
            }
        }
    return p_freeze(p, &out);
}

NodeList p_params(Parser *p) {
    NodeList out;

    p_expect(p, P_LPAREN);
    out = p_param_list(p);
    p_expect(p, P_RPAREN);
    return out;
}

const Node *p_fn(Parser *p, bool pub, bool ct) {
    const Token *t = p_expect_kw(p, KW_FN);
    Node *n = p_node(p, NK_FN, t);
    NodeBuf contracts = { 0 };
    const Words *w = ast_words(p->ast);

    if (pub)
        n->flags |= NF_PUB;
    if (ct)
        n->flags |= NF_CT;
    if (p_accept_kw(p, KW_UNSAFE))
        n->flags |= NF_UNSAFE;
    if ((n->flags & NF_CT) && ((n->flags & NF_UNSAFE) || p->item_unsafe))
        p_fail(p, E_114, t, "a compile-time function cannot be 'unsafe'");
    /* `fn $name(...)` in a quote: keep the splice node so substitution can
     * give the item its name. NK_FN.e is otherwise unused. */
    if (p_peek(p)->kind == TK_SPLICE) {
        n->e = p_splice(p);
    } else {
        if (p_peek(p)->kind != TK_IDENT)
            p_unexpected(p, "a function name");
        n->name = p_ident(p);
    }
    {
        bool head_params = generics_ahead(p) && p->close;

        if (head_params) {
            uint32_t close = p->close[p->i];

            head_params = close != UINT32_MAX && close + 1 < p->n &&
                          p->t[close + 1].kind == TK_PUNCT && p->t[close + 1].id == P_DOT;
        }
        if (head_params || p_at(p, P_DOT)) {
            Node *head = p_node(p, NK_TYPE_HEAD, t);

            head->name = n->name;
            if (head_params)
                head->a = p_generics(p);
            p_expect(p, P_DOT);
            n->a = head;
            if (p_peek(p)->kind == TK_KW) {
                n->name = p_take(p)->sym;
            } else {
                n->name = p_ident(p);
            }
        }
    }
    if (p_at(p, P_LPAREN) && p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_ELLIPSIS) {
        p_take(p);
        p_take(p);
        p_expect(p, P_RPAREN);
        n->flags |= NF_VARIADIC;
    } else if (two_groups(p)) {
        NodeList gen = p_generics(p)->list;
        NodeList par = p_params(p);
        uint32_t total = gen.n + par.n;

        if (total) {
            const Node **v = arena_alloc(ast_arena(p->ast), total * sizeof *v);

            if (gen.n)
                memcpy(v, gen.v, gen.n * sizeof *v);
            if (par.n)
                memcpy(v + gen.n, par.v, par.n * sizeof *v);
            n->list = (NodeList){ v, total };
        }
    } else {
        n->list = p_params(p);
    }
    for (uint32_t i = 0; i < n->list.n; i++)
        if (n->list.v[i]->flags & NF_VARIADIC)
            n->flags |= NF_VARIADIC;
    if (n->list.n && (n->list.v[n->list.n - 1]->flags & NF_VARIADIC))
        n->list.n--;
    if (!(n->flags & NF_CT) || p->in_req)
        for (uint32_t i = 0; i < n->list.n; i++)
            if (n->list.v[i]->flags & NF_REST) {
                Token tk = { 0 };

                tk.file = n->list.v[i]->span.file;
                tk.lo = n->list.v[i]->span.lo;
                tk.hi = n->list.v[i]->span.hi;
                p_fail(p, E_117, &tk, "rest parameters are only allowed in a comptime fn");
            }
    if (p_accept(p, P_ARROW)) {
        n->b = p_type(p);
        if (p_at_kw(p, KW_OR))
            p_fail(p, E_106, p_peek(p), "'or' does not chain");
    } else if (p_at_word(p, ast_words(p->ast)->diverges)) {
        p_take(p);
        n->flags |= NF_DIVERGES;
    }
    /* Scoped capabilities `using (cap: T,...)` (spec/proposals/scoped-capabilities.md). */
    if (p_peek(p)->kind == TK_IDENT && p_peekn(p, 1)->kind == TK_PUNCT &&
        p_peekn(p, 1)->id == P_LPAREN) {
        const char *uw = intern_str(p->ast->in, p_peek(p)->sym, NULL);
        if (uw && strcmp(uw, "using") == 0) {
            NodeList caps;
            uint32_t total;
            p_take(p);
            caps = p_params(p);
            for (uint32_t ci = 0; ci < caps.n; ci++)
                ((Node *)caps.v[ci])->flags |= NF_USING;
            total = n->list.n + caps.n;
            if (caps.n > 0) {
                const Node **v = arena_alloc(ast_arena(p->ast), total * sizeof *v);
                if (n->list.n)
                    memcpy(v, n->list.v, n->list.n * sizeof *v);
                memcpy(v + n->list.n, caps.v, caps.n * sizeof *v);
                n->list = (NodeList){ v, total };
            }
        }
    }
    if ((n->flags & NF_CT) && p_at_word(p, w->where))
        p_fail(p, E_114, p_peek(p), "a compile-time function has no 'where' clause");
    n->d = p_where(p);
    if ((n->flags & NF_CT) &&
        (p_at_word(p, w->requires) || p_at_word(p, w->ensures) || p_at_word(p, w->by)))
        p_fail(p, E_114, p_peek(p), "a compile-time function has no contract");
    p_contracts(p, &contracts);
    n->list2 = p_freeze(p, &contracts);
    if (p_at(p, P_LBRACE)) {
        uint8_t ctf = p->in_ct_fn;

        p->in_ct_fn = (n->flags & NF_CT) != 0;
        n->c = p_block(p);
        p->in_ct_fn = ctf;
    } else {
        /* A bodiless method declaration is an intrinsic declaration in a
           compiler-provided unit (language §6.7 and §13.1's own example
           `fn u32.checked_add(self: u32, b: u32) -> Option(u32);`, rules.md
           B.9), and E114 elsewhere. the generics stage's prelude/ints.craft and
           prelude/floats.craft declare the Q179 method tables this way. */
        if (n->a && !p->opts->compiler_unit)
            p_fail(p, E_114, p_peek(p), "a method declaration needs a body");
        p_expect(p, P_SEMI);
    }
    return p_end(p, n);
}

static const Node *p_decl(Parser *p, NodeKind k, bool pub) {
    const Token *t = p_take(p);
    Node *n = p_node(p, k, t);

    if (pub)
        n->flags |= NF_PUB;
    if (p_peek(p)->kind == TK_KW)
        p_fail(p, E_113, p_peek(p), "'%s' is a reserved word", kw_name((Kw)p_peek(p)->id));
    if (p_peek(p)->kind != TK_IDENT)
        p_unexpected(p, "a name");
    n->name = p_ident(p);
    if (p_accept(p, P_COLON))
        n->a = p_type(p);
    if (p_accept(p, P_ASSIGN)) {
        n->b = p_expr(p);
    } else if (k == NK_CONST && !(p->opts->compiler_unit && pub)) {
        p_fail(p, E_116, t, "a const item needs an initializer");
    }
    p_expect(p, P_SEMI);
    return p_end(p, n);
}

const Node *p_struct(Parser *p, bool pub) {
    const Token *t = p_expect_kw(p, KW_STRUCT);
    Node *n = p_node(p, NK_STRUCT, t);
    NodeBuf fields = { 0 };

    if (pub)
        n->flags |= NF_PUB;
    n->name = p_ident(p);
    if (generics_ahead(p))
        n->a = p_generics(p);
    n->b = p_where(p);
    if (p_accept(p, P_SEMI)) {
        n->flags |= NF_INTRINSIC;
        return p_end(p, n);
    }
    p_expect(p, P_LBRACE);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        const Token *ft = p_peek(p);
        Node *f = p_node(p, NK_FIELD, ft);

        if (p_accept_kw(p, KW_PUB))
            f->flags |= NF_PUB;
        if (ghost_word(p, p_peek(p)) && p_peekn(p, 1)->kind == TK_IDENT &&
            p_peekn(p, 2)->kind == TK_PUNCT && p_peekn(p, 2)->id == P_COLON) {
            p_take(p);
            f->flags |= NF_GHOST;
        }
        f->name = p_ident(p);
        p_expect(p, P_COLON);
        f->a = p_type(p);
        if (p_accept(p, P_ASSIGN))
            f->b = p_expr(p);
        p_buf_push(p, &fields, p_end(p, f));
        if (!p_accept(p, P_COMMA))
            break;
    }
    p_expect(p, P_RBRACE);
    if (p_at_word(p, ast_words(p->ast)->where)) {
        p_take(p);
        n->c = p_expr(p);
        p_expect(p, P_SEMI);
    }
    n->list = p_freeze(p, &fields);
    return p_end(p, n);
}

const Node *p_union(Parser *p, bool pub) {
    const Token *t = p_expect_kw(p, KW_UNION);
    Node *n = p_node(p, NK_UNION, t);
    NodeBuf fields = { 0 };

    if (pub)
        n->flags |= NF_PUB;
    n->name = p_ident(p);
    if (generics_ahead(p))
        n->a = p_generics(p);
    n->b = p_where(p);
    p_expect(p, P_LBRACE);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        const Token *ft = p_peek(p);
        Node *f = p_node(p, NK_FIELD, ft);

        if (p_accept_kw(p, KW_PUB))
            f->flags |= NF_PUB;
        if (ghost_word(p, p_peek(p)) && p_peekn(p, 1)->kind == TK_IDENT &&
            p_peekn(p, 2)->kind == TK_PUNCT && p_peekn(p, 2)->id == P_COLON) {
            p_take(p);
            f->flags |= NF_GHOST;
        }
        f->name = p_ident(p);
        p_expect(p, P_COLON);
        f->a = p_type(p);
        p_buf_push(p, &fields, p_end(p, f));
        if (!p_accept(p, P_COMMA))
            break;
    }
    p_expect(p, P_RBRACE);
    if (p_at_word(p, ast_words(p->ast)->where)) {
        p_take(p);
        n->c = p_expr(p);
        p_expect(p, P_SEMI);
    }
    n->list = p_freeze(p, &fields);
    return p_end(p, n);
}

const Node *p_enum(Parser *p, bool pub) {
    const Token *t = p_expect_kw(p, KW_ENUM);
    Node *n = p_node(p, NK_ENUM, t);
    NodeBuf vs = { 0 };

    if (pub)
        n->flags |= NF_PUB;
    n->name = p_ident(p);
    if (generics_ahead(p))
        n->a = p_generics(p);
    if (p_accept(p, P_COLON))
        n->c = p_type(p);
    n->b = p_where(p);
    p_expect(p, P_LBRACE);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        const Token *vt = p_peek(p);
        Node *v = p_node(p, NK_VARIANT, vt);

        v->name = p_ident(p);
        if (p_at(p, P_LPAREN)) {
            NodeBuf payload = { 0 };

            p_take(p);
            if (!p_at(p, P_RPAREN))
                for (;;) {
                    p_buf_push(p, &payload, p_type(p));
                    if (!p_accept(p, P_COMMA))
                        break;
                }
            p_expect(p, P_RPAREN);
            v->list = p_freeze(p, &payload);
        }
        /* The grammar puts the discriminant after the payload:
           variant = ident [ "(" types ")" ] [ "=" const_expr ] */
        if (p_accept(p, P_ASSIGN))
            v->a = p_expr(p);
        p_buf_push(p, &vs, p_end(p, v));
        if (!p_accept(p, P_COMMA))
            break;
    }
    p_expect(p, P_RBRACE);
    n->list = p_freeze(p, &vs);
    return p_end(p, n);
}

const Node *p_type_alias(Parser *p, bool pub) {
    const Token *t = p_expect_kw(p, KW_TYPE);
    Node *n = p_node(p, NK_TYPE_ALIAS, t);

    if (pub)
        n->flags |= NF_PUB;
    n->name = p_ident(p);
    if (p_at(p, P_LPAREN))
        n->a = p_generics(p);
    p_expect(p, P_ASSIGN);
    n->b = p_type(p);
    p_expect(p, P_SEMI);
    return p_end(p, n);
}

const Node *p_extern_block(Parser *p) {
    const Token *t = p_expect_kw(p, KW_EXTERN);
    Node *n = p_node(p, NK_EXTERN, t);
    NodeBuf members = { 0 };

    if (p_peek(p)->kind == TK_STRING)
        n->name = p_take(p)->sym;
    p_expect(p, P_LBRACE);
    p->extern_block++;
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        if (p_at_kw(p, KW_FN) || p_at_kw(p, KW_UNSAFE)) {
            bool unsafe = p_accept_kw(p, KW_UNSAFE);
            const Node *fn = p_fn(p, false, false);

            ((Node *)fn)->flags |= NF_FOREIGN;
            if (unsafe)
                ((Node *)fn)->flags |= NF_UNSAFE;
            p_buf_push(p, &members, fn);
        } else if (p_at_kw(p, KW_TYPE)) {
            const Token *tt = p_take(p);
            Node *ft = p_node(p, NK_FOREIGN_TYPE, tt);

            ft->name = p_ident(p);
            p_expect(p, P_SEMI);
            p_buf_push(p, &members, p_end(p, ft));
        } else if (p_at_kw(p, KW_VAR) || p_at_kw(p, KW_CONST)) {
            bool is_var = p_at_kw(p, KW_VAR);
            const Token *vt = p_take(p);
            Node *vd = p_node(p, is_var ? NK_VAR : NK_CONST, vt);

            vd->name = p_ident(p);
            p_expect(p, P_COLON);
            vd->a = p_type(p);
            vd->flags |= NF_FOREIGN;
            p_expect(p, P_SEMI);
            p_buf_push(p, &members, p_end(p, vd));
        } else {
            p_unexpected(p, "a foreign member");
        }
    }
    p_expect(p, P_RBRACE);
    n->list = p_freeze(p, &members);
    return p_end(p, n);
}

static Token tok_of_node(const Node *n) {
    Token tk = { 0 };

    tk.file = n->span.file;
    tk.lo = n->span.lo;
    tk.hi = n->span.hi;
    return tk;
}

static bool prop_type_node(Parser *p, const Node *n) {
    return n && n->kind == NK_PATH && n->name &&
           strcmp(node_text(p->ast, n->name), "prop") == 0;
}

static bool builtin_type_word(Parser *p, const Node *n) {
    static const char *const words[] = {
        "i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "usize", "isize",
        "f32", "f64", "bool", "char", "void", "c_char", "c_int", "c_long", NULL
    };
    const char *text;

    if (!n || (n->kind != NK_PATH && n->kind != NK_IDENT) || !n->name)
        return false;
    text = node_text(p->ast, n->name);
    for (uint32_t i = 0; words[i]; i++)
        if (strcmp(text, words[i]) == 0)
            return true;
    return false;
}

/* `macro name(params) -> R { block }`: a checked synonym of `comptime fn`
   (§3.1). The result may not be `prop` (E112, naming `theorem`) and the
   declaration may not be body-less (E116, naming the canonical form). */
static const Node *p_macro(Parser *p, bool pub) {
    const Token *t = p_take(p);
    Node *n = p_node(p, NK_FN, t);

    if (pub)
        n->flags |= NF_PUB;
    n->flags |= NF_CT;
    if (p_peek(p)->kind != TK_IDENT)
        p_unexpected(p, "a macro name");
    n->name = p_ident(p);
    n->list = p_params(p);
    p_expect(p, P_ARROW);
    n->b = p_type(p);
    if (prop_type_node(p, n->b)) {
        Token tk = tok_of_node(n->b);

        p_fail(p, E_112, &tk, "a macro may not return 'prop': write 'theorem' for a proof");
    }
    if (!p_at(p, P_LBRACE)) {
        if (p_at(p, P_SEMI)) {
            Token tk = tok_of_node(n->b);

            p_fail(p, E_116, &tk,
                   "a body-less macro is an intrinsic: write 'comptime fn %s(...) -> ...;' in a compiler-provided unit",
                   node_text(p->ast, n->name));
        }
        p_unexpected(p, "a macro body");
    }
    {
        uint8_t ctf = p->in_ct_fn;

        p->in_ct_fn = 1;
        n->c = p_block(p);
        p->in_ct_fn = ctf;
    }
    return p_end(p, n);
}

/* `theorem name(params) -> P [by mode] (| block)` (§2.4, §9.9). The node
   returned carries the canonical pair: an NK_LAW, and with a body the NK_FN
   proof def `comptime fn name(...) -> P { body }` (unit-local: `vis` applies
   to the law only). A body implies `by proof`; a body with any other mode
   is E515. No body and no mode is an open theorem. */
static const Node *p_theorem(Parser *p, bool pub) {
    const Token *t = p_take(p);
    const Words *w = ast_words(p->ast);
    Node *wrap = p_node(p, NK_THEOREM, t);
    Node *law = p_node(p, NK_LAW, t);
    NodeBuf params = { 0 };
    NodeBuf items = { 0 };
    const Node *prop;
    const Node *dis = NULL;

    if (pub) {
        law->flags |= NF_PUB;
        wrap->flags |= NF_PUB;
    }
    if (p_peek(p)->kind != TK_IDENT)
        p_unexpected(p, "a theorem name");
    law->name = p_ident(p);
    wrap->name = law->name;
    p_expect(p, P_LPAREN);
    if (!p_at(p, P_RPAREN))
        for (;;) {
            const Token *pt = p_peek(p);
            Node *pa = p_node(p, NK_PARAM, pt);

            pa->name = p_ident(p);
            if (p_accept(p, P_COLON))
                pa->a = p_type(p);
            p_buf_push(p, &params, p_end(p, pa));
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RPAREN);
    law->list = p_freeze(p, &params);
    p_expect(p, P_ARROW);
    prop = p_cond_expr(p);
    if (builtin_type_word(p, prop)) {
        Token tk = tok_of_node(prop);

        p_fail(p, E_112, &tk, "a theorem must state a proposition, not the type '%s'",
               node_text(p->ast, prop->name));
    }
    law->a = prop;
    if (p_at_word(p, w->by)) {
        p_take(p);
        dis = p_discharge(p);
    }
    if (p_at(p, P_LBRACE)) {
        if (dis && !(dis->aux == DIS_PROOF && !dis->a)) {
            Token tk = tok_of_node(dis);

            p_fail(p, E_515, &tk, "a theorem with a body must be discharged 'by proof'");
        }
        if (!dis) {
            Node *d = p_node(p, NK_DISCHARGE, t);

            d->aux = DIS_PROOF;
            d->span = (Span){ t->file, t->lo, t->hi };
            dis = d;
        }
        law->b = dis;
        {
            Node *fn = p_node(p, NK_FN, t);

            fn->flags |= NF_CT;
            fn->name = law->name;
            fn->list = law->list;
            fn->b = prop;
            fn->c = p_block(p);
            p_buf_push(p, &items, p_end(p, law));
            p_buf_push(p, &items, p_end(p, fn));
        }
        wrap->list = p_freeze(p, &items);
        return p_end(p, wrap);
    }
    law->b = dis;
    p_expect(p, P_SEMI);
    p_buf_push(p, &items, p_end(p, law));
    wrap->list = p_freeze(p, &items);
    return p_end(p, wrap);
}

const Node *p_item_body(Parser *p, bool pub) {
    const Words *w = ast_words(p->ast);

    p_check_foreign_word(p, p_peek(p));

    /* E112: a surface head outside the declaration position its form allows. */
    if (p_at_word(p, w->comptime) && !(p_peekn(p, 1)->kind == TK_KW && p_peekn(p, 1)->id == KW_FN))
        p_fail(p, E_112, p_peek(p),
               "'comptime' must be followed by 'fn' in a declaration: write 'comptime fn name(...)'");
    if (p_at_word(p, w->macro) && p_peekn(p, 1)->kind != TK_IDENT &&
        !(p_peekn(p, 1)->kind == TK_PUNCT && (p_peekn(p, 1)->id == P_LPAREN || p_peekn(p, 1)->id == P_DOT)))
        p_fail(p, E_112, p_peek(p),
               "'macro' must head a declaration: write 'macro name(...) -> R { ... }'");
    if (p_peek(p)->kind == TK_SPLICE)
        return p_splice(p);
    if (p_at_kw(p, KW_FN))
        return p_fn(p, pub, false);
    if (p_at_word(p, w->comptime) && p_peekn(p, 1)->kind == TK_KW &&
        p_peekn(p, 1)->id == KW_FN) {
        const Token *cttok = p_take(p);
        const Node *fn = p_fn(p, pub, true);

        /* The span starts at `comptime`, so the source slice an interface
           carries for a comptime fn ("comptime fn name(...)...") reparses
           as a compile-time function. */
        ((Node *)fn)->span.lo = cttok->lo;
        return fn;
    }
    if (p_at_word(p, w->macro) && p_peekn(p, 1)->kind == TK_IDENT)
        return p_macro(p, pub);
    if (p_at_word(p, w->theorem) && p_peekn(p, 1)->kind == TK_IDENT)
        return p_theorem(p, pub);
    if (p_at_kw(p, KW_STRUCT))
        return p_struct(p, pub);
    if (p_at_kw(p, KW_UNION))
        return p_union(p, pub);
    if (p_at_kw(p, KW_ENUM))
        return p_enum(p, pub);
    if (p_at_kw(p, KW_TYPE))
        return p_type_alias(p, pub);
    if (p_at_kw(p, KW_CONST))
        return p_decl(p, NK_CONST, pub);
    if (p_at_kw(p, KW_VAR))
        return p_decl(p, NK_VAR, pub);
    if (p_at_kw(p, KW_WHEN))
        return p_when(p, PC_ITEM);
    if (p_import_ahead(p)) {
        if (pub)
            p_fail(p, E_114, p_peek(p), "an import cannot be pub");
        return p_import(p);
    }
    if (p_at_word(p, w->pragma)) {
        const Token *pt = p_take(p);
        Node *n = p_node(p, NK_PRAGMA, pt);
        NodeBuf args = { 0 };

        p_expect(p, P_LPAREN);
        if (!p_at(p, P_RPAREN))
            for (;;) {
                p_buf_push(p, &args, p_expr(p));
                if (!p_accept(p, P_COMMA))
                    break;
            }
        p_expect(p, P_RPAREN);
        p_expect(p, P_SEMI);
        n->list = p_freeze(p, &args);
        if (n->list.n == 1 && n->list.v[0]->kind == NK_IDENT)
            n->name = n->list.v[0]->name;
        return p_end(p, n);
    }
    if (p_at_kw(p, KW_EXTERN)) {
        if (pub)
            p_fail(p, E_114, p_peek(p), "an extern block cannot be pub");
        return p_extern_block(p);
    }
    if (p_at_kw(p, KW_TEST)) {
        const Token *t = p_take(p);
        Node *n = p_node(p, NK_TEST, t);

        /* Q195: the name is any expression; E212 for a non-string is
           reported by the HIR layer after parsing. */
        n->a = p_expr(p);
        n->b = p_block(p);
        return p_end(p, n);
    }
    if (p_at_word(p, w->protocol))
        return p_requirement(p, pub);
    if (p_at_word(p, w->implement))
        return p_satisfy(p);
    if (p_peek(p)->kind == TK_IDENT && p_peekn(p, 1)->kind == TK_PUNCT &&
        (p_peekn(p, 1)->id == P_LPAREN || p_peekn(p, 1)->id == P_DOT ||
         p_peekn(p, 1)->id == P_BANG)) {
        const Token *t = p_peek(p);
        Node *n = p_node(p, NK_ITEM_CALL, t);

        n->a = p_postfix(p);
        p_expect(p, P_SEMI);
        return p_end(p, n);
    }
    p_unexpected(p, "an item");
}
static bool attr_group_attached(Parser *p, uint32_t open) {
    uint32_t cl = p->close ? p->close[open] : UINT32_MAX;

    if (cl == UINT32_MAX || cl + 1 >= p->n)
        return false;
    return !(p->t[cl + 1].kind == TK_PUNCT && p->t[cl + 1].id == P_SEMI);
}

/* `path!(...)` / `path!{...}` / `path![...]` before an item, with no `;`. */
static bool item_macro_attr_ahead(Parser *p) {
    uint32_t j = p->i;

    if (j >= p->n || p->t[j].kind != TK_IDENT)
        return false;
    j++;
    while (j + 1 < p->n && p->t[j].kind == TK_PUNCT && p->t[j].id == P_DOT &&
           p->t[j + 1].kind == TK_IDENT)
        j += 2;
    if (j + 1 >= p->n || p->t[j].kind != TK_PUNCT || p->t[j].id != P_BANG)
        return false;
    j++;
    if (p->t[j].kind != TK_PUNCT ||
        (p->t[j].id != P_LPAREN && p->t[j].id != P_LBRACE && p->t[j].id != P_LBRACK))
        return false;
    return attr_group_attached(p, j);
}

/* Contextual `derive(p1, p2, ...)` with no `;` before an item. */
static bool derive_attr_ahead(Parser *p) {
    uint32_t j = p->i;

    if (j + 1 >= p->n || p->t[j].kind != TK_IDENT ||
        strcmp(node_text(p->ast, p->t[j].sym), "derive") != 0)
        return false;
    if (p->t[j + 1].kind != TK_PUNCT || p->t[j + 1].id != P_LPAREN)
        return false;
    return attr_group_attached(p, j + 1);
}

static const Node *parse_derive_attr(Parser *p) {
    const Token *t = p_take(p);
    Node *n = p_node(p, NK_DERIVE, t);
    NodeBuf paths = { 0 };

    p_expect(p, P_LPAREN);
    if (p_at(p, P_RPAREN))
        p_fail(p, E_114, p_peek(p), "derive needs at least one path");
    for (;;) {
        p_buf_push(p, &paths, p_path(p));
        if (!p_accept(p, P_COMMA))
            break;
        if (p_at(p, P_RPAREN))
            break;
    }
    p_expect(p, P_RPAREN);
    n->list = p_freeze(p, &paths);
    return p_end(p, n);
}

static const Node *parse_item_attr(Parser *p) {
    const Token *t = p_peek(p);
    Node *callee;
    Node *n;

    if (t->kind != TK_IDENT)
        p_unexpected(p, "an item attribute macro path");
    p_take(p);
    callee = p_node(p, NK_IDENT, t);
    callee->name = t->sym;
    (void)p_end(p, callee);
    while (p_at(p, P_DOT) && p_peekn(p, 1)->kind == TK_IDENT) {
        const Token *dt = p_take(p);
        Node *d = p_node(p, NK_DOT, dt);

        d->a = callee;
        d->name = p_take(p)->sym;
        callee = (Node *)p_end(p, d);
    }
    {
        const Token *bt = p_expect(p, P_BANG);
        Node *call = p_node(p, NK_CALL, bt);

        call->a = callee;
        if (p_at(p, P_LPAREN)) {
            NodeBuf args = { 0 };

            p_take(p);
            if (!p_at(p, P_RPAREN))
                for (;;) {
                    p_buf_push(p, &args, p_expr(p));
                    if (!p_accept(p, P_COMMA))
                        break;
                }
            p_expect(p, P_RPAREN);
            call->list = p_freeze(p, &args);
        } else if (p_at(p, P_LBRACE) || p_at(p, P_LBRACK)) {
            Punct open = p_at(p, P_LBRACE) ? P_LBRACE : P_LBRACK;
            const Node **arg = arena_alloc(ast_arena(p->ast), sizeof *arg);
            Node *q = p_node(p, NK_QUOTE, bt);

            q->a = p_toktree_delim(p, open);
            (void)p_end(p, q);
            call->flags |= NF_MACRO_CALL;
            arg[0] = q;
            call->list = (NodeList){ arg, 1 };
        } else {
            p_unexpected(p, "an attribute macro argument list");
        }
        n = p_node(p, NK_ITEM_ATTR, t);
        n->a = p_end(p, call);
    }
    return p_end(p, n);
}


static const Node *pragma_item(Parser *p) {
    const Token *pt = p_take(p);
    Node *n = p_node(p, NK_PRAGMA, pt);
    NodeBuf args = { 0 };

    p_expect(p, P_LPAREN);
    if (!p_at(p, P_RPAREN))
        for (;;) {
            p_buf_push(p, &args, p_expr(p));
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RPAREN);
    n->list = p_freeze(p, &args);
    if (n->list.n == 1 && n->list.v[0]->kind == NK_IDENT)
        n->name = n->list.v[0]->name;
    return n;
}

const Node *p_item(Parser *p) {
    bool pub;
    bool unsafe;
    const Node *n;
    NodeBuf pragmas = { 0 };

    for (;;) {
        if (p_at_word(p, ast_words(p->ast)->pragma)) {
            const Node *pr = pragma_item(p);

            if (p_accept(p, P_SEMI))
                return p_end(p, (Node *)pr);
            p_buf_push(p, &pragmas, pr);
            continue;
        }
        if (derive_attr_ahead(p)) {
            p_buf_push(p, &pragmas, parse_derive_attr(p));
            continue;
        }
        if (item_macro_attr_ahead(p)) {
            p_buf_push(p, &pragmas, parse_item_attr(p));
            continue;
        }
        break;
    }
    pub = p_accept_kw(p, KW_PUB);
    unsafe = p_accept_kw(p, KW_UNSAFE);

    /* `pub` and `unsafe` may follow the item pragmas, so they are accepted
       again here before the item form is chosen: `pragma(cold) pub extern
       "C" fn...` used to reach the extern-block branch and be rejected as
       "an extern block cannot be pub" (SY-conc). */
    if (!pub)
        pub = p_accept_kw(p, KW_PUB);
    if (!unsafe)
        unsafe = p_accept_kw(p, KW_UNSAFE);
    if (p_at_kw(p, KW_EXTERN) && p_peekn(p, 1)->kind == TK_STRING &&
        p_peekn(p, 2)->kind == TK_KW && p_peekn(p, 2)->id == KW_FN) {
        const Token *t = p_take(p);
        const Token *abi_tok = p_take(p);
        const char *abi = node_text(p->ast, abi_tok->sym);
        Node *fn;

        /* `"C"` is the only ABI the language defines (§13.3); any other
           string used to be parsed and thrown away, so `extern "stdcall"`
           was silently treated as C. */
        if (strcmp(abi, "C") != 0)
            p_fail(p, E_114, abi_tok, "unknown ABI \"%s\": Craft defines only \"C\"", abi);
        fn = (Node *)p_fn(p, pub, false);
        fn->flags |= NF_EXPORT;
        if (unsafe)
            fn->flags |= NF_UNSAFE;
        if (pragmas.n)
            fn->pragmas = p_freeze(p, &pragmas);
        (void)t;
        return fn;
    }
    p->item_unsafe = unsafe;
    n = p_item_body(p, pub);
    p->item_unsafe = 0;
    if (unsafe)
        ((Node *)n)->flags |= NF_UNSAFE;
    if (n->kind == NK_FN && (n->flags & NF_VARIADIC) && n->c &&
        !(n->flags & (NF_FOREIGN | NF_EXPORT))) {
        Token tk = { 0 };

        tk.file = n->span.file;
        tk.lo = n->span.lo;
        tk.hi = n->span.hi;
        p_fail(p, E_114, &tk, "a variadic function must be foreign");
    }
    if (pragmas.n)
        ((Node *)n)->pragmas = p_freeze(p, &pragmas);
    return n;
}

/* One item with its own recovery point: a bad item is skipped to the next
 * item start instead of aborting the file. */
static const Node *one_item(Parser *p) {
    Recover r;
    const Node *n;

    p_rec_push(p, &r, SYNC_ITEM, UINT32_MAX);
    if (setjmp(r.jb) == 0) {
        n = p_item(p);
        p_rec_pop(p, &r);
        return n;
    }
    (void)p_recover(p, &r);
    return NULL;
}

const Node *p_file(Parser *p) {
    const Token *t = p_peek(p);
    NodeBuf items = { 0 };
    Node *n;
    bool seen_item = false;

    while (p_peek(p)->kind != TK_EOF) {
        uint32_t start = p->i;
        const Node *it = one_item(p);

        if (p->i == start)
            p_take(p);
        if (it) {
            if (it->kind == NK_PRAGMA && seen_item) {
                Token tk = { 0 };

                tk.file = it->span.file;
                tk.lo = it->span.lo;
                tk.hi = it->span.hi;
                p_fail(p, E_205, &tk, "a file pragma must be before any item");
            }
            if (it->kind != NK_PRAGMA)
                seen_item = true;
            p_buf_push(p, &items, it);
        }
    }
    p_fstring_sink_optimize(p, &items);
    if (p_has_fstring(p)) {
        NodeBuf all = { 0 };
        uint32_t k = 0;

        while (k < items.n && items.v[k] && items.v[k]->kind == NK_PRAGMA)
            p_buf_push(p, &all, items.v[k++]);
        p_buf_push(p, &all, p_fstring_import(p, "$fstr_str", "std/str.craft"));
        p_buf_push(p, &all, p_fstring_import(p, "$fstr_fmt", "std/fmt.craft"));
        if (p->need_fstr_meta)
            p_buf_push(p, &all, p_fstring_import(p, "$fstr_meta", "std/meta.craft"));
        if (p->need_fstr_io)
            p_buf_push(p, &all, p_fstring_import(p, "$fstr_io", "std/io.craft"));
        while (k < items.n)
            p_buf_push(p, &all, items.v[k++]);
        items = all;
    }
    n = p_node(p, NK_FILE, t);
    n->list = p_freeze(p, &items);
    n->span.hi = p_prev(p)->hi;
    return n;
}

const Node *p_gparam(Parser *p) {
    const Token *t = p_peek(p);
    Node *n = p_node(p, NK_GPARAM, t);

    if (p_accept_kw(p, KW_CONST)) {
        n->aux = GP_CONST;
        if (p_peek(p)->kind != TK_IDENT)
            p_unexpected(p, "a const generic parameter");
        n->name = p_ident(p);
        p_expect(p, P_COLON);
        n->a = p_type(p);
        return p_end(p, n);
    }
    if (ghost_word(p, p_peek(p)) && p_peekn(p, 1)->kind == TK_IDENT &&
        p_peekn(p, 2)->kind == TK_PUNCT && p_peekn(p, 2)->id == P_COLON) {
        p_take(p);
        n->aux = GP_CONST;
        n->flags |= NF_GHOST;
        n->name = p_ident(p);
        p_expect(p, P_COLON);
        n->a = p_type(p);
        return p_end(p, n);
    }
    if (t->kind != TK_IDENT)
        p_unexpected(p, "a generic parameter");
    n->name = p_ident(p);
    p_expect(p, P_COLON);
    if (p_accept_kw(p, KW_TYPE)) {
        n->aux = GP_TYPE;
    } else if (p_at_word(p, intern(ast_interner(p->ast), "lifetime", 8))) {
        p_take(p);
        n->aux = GP_LIFETIME;
        {
            NodeBuf bounds = { 0 };

            while (p_accept(p, P_PLUS)) {
                const Token *b = p_peek(p);
                Node *lt = p_node(p, NK_LIFETIME, b);

                lt->name = p_ident(p);
                p_buf_push(p, &bounds, p_end(p, lt));
            }
            n->list = p_freeze(p, &bounds);
        }
    } else {
        /* A typed generic parameter written without the `const` keyword
           (`fn offset_of(R: u64)(...)` in the tensor stress sketch) is the
           legacy spelling of a `const` parameter; the type must still be an
           integer, `bool` or `char` type (decl_rules.c). */
        n->aux = GP_CONST;
        n->a = p_type(p);
    }
    return p_end(p, n);
}

/* One constraint of a where clause: `R(args)` universally.  The former
 * `T: R` sugar was removed by grammar simplification Tier 2 (2.3, option B). */
const Node *p_constraint(Parser *p) {
    const Token *ct = p_peek(p);
    Node *c = p_node(p, NK_CONSTRAINT, ct);

    c->a = p_path(p);
    if (p_at(p, P_LPAREN))
        c->list = p_type_args(p);
    return p_end(p, c);
}

const Node *p_where(Parser *p) {
    const Token *t;
    Node *n;
    NodeBuf cs = { 0 };

    if (!p_at_word(p, ast_words(p->ast)->where))
        return NULL;
    t = p_take(p);
    for (;;) {
        if (p_peek(p)->kind == TK_SPLICE) {
            Node *sp = (Node *)p_splice(p);

            p_buf_push(p, &cs, p_end(p, sp));
        } else {
            p_buf_push(p, &cs, p_constraint(p));
        }
        if (!p_accept(p, P_COMMA))
            break;
    }
    n = p_node(p, NK_WHERE, t);
    n->list = p_freeze(p, &cs);
    return p_end(p, n);
}

const Node *p_generics(Parser *p) {
    const Token *t = p_expect(p, P_LPAREN);
    NodeBuf gs = { 0 };
    Node *n;

    if (!p_at(p, P_RPAREN))
        for (;;) {
            if (p_peek(p)->kind == TK_SPLICE) {
                Node *sp = (Node *)p_splice(p);

                p_buf_push(p, &gs, p_end(p, sp));
            } else {
                p_buf_push(p, &gs, p_gparam(p));
            }
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RPAREN);
    n = p_node(p, NK_GENERICS, t);
    n->list = p_freeze(p, &gs);
    return p_end(p, n);
}

/* `out` is a contextual word (a plain identifier) in a protocol's
   parameter list only (grammar.md): `protocol R(T: type, out U: type)`. */
static bool req_out_word(Parser *p) {
    const Token *t = p_peek(p);

    return t->kind == TK_IDENT && strcmp(node_text(p->ast, t->sym), "out") == 0 &&
           p_peekn(p, 1)->kind == TK_IDENT && p_peekn(p, 2)->kind == TK_PUNCT &&
           p_peekn(p, 2)->id == P_COLON;
}

const Node *p_req_generics(Parser *p) {
    const Token *t = p_expect(p, P_LPAREN);
    NodeBuf gs = { 0 };
    Node *n;
    bool saw_out = false;

    if (!p_at(p, P_RPAREN))
        for (;;) {
            Node *gp;

            if (req_out_word(p)) {
                if (gs.n == 0)
                    p_fail(p, E_114, p_peek(p),
                           "a protocol needs at least one input parameter before `out`");
                p_take(p);
                gp = (Node *)p_gparam(p);
                if (gp->aux != GP_TYPE)
                    p_fail(p, E_114, t, "`out` applies only to a `type` parameter");
                gp->flags |= NF_OUT;
                saw_out = true;
            } else {
                gp = (Node *)p_gparam(p);
                if (saw_out)
                    p_fail(p, E_114, p_peek(p),
                           "an `out` parameter must follow the input parameters");
            }
            p_buf_push(p, &gs, gp);
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RPAREN);
    n = p_node(p, NK_GENERICS, t);
    n->list = p_freeze(p, &gs);
    return p_end(p, n);
}
