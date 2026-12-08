#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

const Node *p_type_arg(Parser *p) {
    if (p_type_start(p_peek(p)))
        return p_type(p);

    return p_expr(p);
}

NodeList p_type_args(Parser *p) {
    NodeBuf args = { 0 };

    p_expect(p, P_LPAREN);
    if (!p_at(p, P_RPAREN))
        for (;;) {
            p_buf_push(p, &args, p_type_arg(p));
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RPAREN);
    return p_freeze(p, &args);
}
