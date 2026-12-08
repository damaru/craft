#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

const Node *p_arg_term(Parser *p) {
    return p_expr(p);
}

NodeList p_args(Parser *p) {
    NodeBuf out = { 0 };

    if (!p_at(p, P_RPAREN))
        for (;;) {
            p_buf_push(p, &out, p_arg_term(p));
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RPAREN);
    return p_freeze(p, &out);
}
