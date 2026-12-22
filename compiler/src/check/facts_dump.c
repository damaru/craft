/* `--dump-facts` (`facts_dump`): the proof event list of one body, in the
 * deterministic format of compiler/docs/sir.md ("--dump-facts").
 *
 *   facts <body-name>
 *   P<pt>: <kind> root=<_<local>|-> loan=<l<k>|-> hir=<hir|-> at=<pos>
 *
 * Events come from the public `BodyFacts` query API (`facts_body`,
 * `facts_at`), in the sorted order `facts_at` serves them: by `SirPt`, then
 * recorded order at the same point. `<kind>` is `mut-loan`, `raw-expose`,
 * `assign`, `unsafe-enter` or `unsafe-exit`; `root=-` when the event has no
 * local root (a global or an absent root), `loan=-` when it carries no loan,
 * `hir=-` for an absent HIR id. The whole dump is assembled in an `Sb` and
 * written once, so it never interleaves with another stream. */

#include <string.h>

#include "facts.h"

#include "intern.h"
#include "strbuf.h"

static const char *fact_kind_word(uint8_t k) {
    switch (k) {
    case FEV_MUT_LOAN: return "mut-loan";
    case FEV_RAW_EXPOSE: return "raw-expose";
    case FEV_ASSIGN: return "assign";
    case FEV_UNSAFE_ENTER: return "unsafe-enter";
    case FEV_UNSAFE_EXIT: return "unsafe-exit";
    default: return "?";
    }
}

static void put_name(Sb *b, Sym s) {
    const char *p = s ? intern_str_any(s) : NULL;

    if (!p || !p[0])
        sb_putc(b, '-');
    else
        sb_puts(b, p);
}

void facts_dump(FILE *out, const BodyFacts *f) {
    const SirBody *body = facts_body(f);
    Sb sb;
    uint32_t pt;

    if (!out || !f || !body)
        return;
    sb_init(&sb);
    sb_puts(&sb, "facts ");
    put_name(&sb, body->name);
    sb_putc(&sb, '\n');
    for (pt = 0; pt < body->npoints; pt++) {
        const FactEvent *ev;
        uint32_t n = 0, i;

        ev = facts_at(f, pt, &n);
        for (i = 0; i < n; i++) {
            const FactEvent *e = &ev[i];

            sb_printf(&sb, "P%u: %s root=", (unsigned)pt,
                      fact_kind_word(e->kind));
            if (e->root == SIR_NONE)
                sb_putc(&sb, '-');
            else
                sb_printf(&sb, "_%u", (unsigned)e->root);
            sb_puts(&sb, " loan=");
            if (e->loan == SIR_NONE)
                sb_putc(&sb, '-');
            else
                sb_printf(&sb, "l%u", (unsigned)e->loan);
            sb_puts(&sb, " hir=");
            if (e->hir == SIR_NONE)
                sb_putc(&sb, '-');
            else
                sb_printf(&sb, "%u", (unsigned)e->hir);
            sb_printf(&sb, " at=%u:%u\n", (unsigned)e->pos.file,
                      (unsigned)e->pos.off);
        }
    }
    if (sb.p && sb.n)
        (void)fwrite(sb.p, 1, sb.n, out);
    sb_free(&sb);
}
