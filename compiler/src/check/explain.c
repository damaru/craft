/* `--explain-drops` (`explain_drops`; alias `--dump-drops`)
 * (compiler/docs/sir.md "--explain-drops", spec/borrow-checker.md §10.7).
 *
 * One line per `ST_DROP` in the final elaborated SIR of a body and its
 * closure children, in body order, block order, point order:
 *
 *   drop <kind> <place> in <body-name> P<pt> @<origin>
 *
 * `<kind>` is the drop-kind word (`scope`, `temp`, `overwrite`, `explicit`,
 * `inserted`, `unbound`); `<place>` is the SIR place spelling (`_<i>` or
 * `g<k>` with projections); `<origin>` is the full origin suffix including
 * any defer-copy id and exit-edge number.  Bodies with no drops print
 * nothing, and there is no header or footer.  The output is assembled in an
 * `Sb` and written once, so it is deterministic and never interleaves with
 * another stream. */

#include <string.h>

#include "check.h"

#include "intern.h"
#include "strbuf.h"

static const char *explain_drop_word(uint8_t k) {
    switch (k) {
    case DROP_SCOPE: return "scope";
    case DROP_TEMP: return "temp";
    case DROP_OVERWRITE: return "overwrite";
    case DROP_EXPLICIT: return "explicit";
    case DROP_INSERTED: return "inserted";
    case DROP_UNBOUND: return "unbound";
    default: return "?";
    }
}

static void explain_name(Sb *b, Sym s) {
    const char *p = s ? intern_str_any(s) : NULL;

    if (!p || !p[0])
        sb_putc(b, '-');
    else
        sb_puts(b, p);
}

static void explain_place(Sb *b, const SirPlace *p) {
    uint32_t i;

    if (!p) {
        sb_putc(b, '-');
        return;
    }
    if (p->base == PB_LOCAL)
        sb_printf(b, "_%u", (unsigned)p->id);
    else if (p->base == PB_GLOBAL)
        sb_printf(b, "g%u", (unsigned)p->id);
    else
        sb_printf(b, "?%u", (unsigned)p->base);
    if (!p->proj)
        return;
    for (i = 0; i < p->nproj; i++) {
        const SirProj *pr = &p->proj[i];

        switch (pr->kind) {
        case PJ_FIELD:
            sb_printf(b, ".%u", (unsigned)pr->idx);
            break;
        case PJ_INDEX:
            if (pr->key == SIR_NONE)
                sb_puts(b, "[*]");
            else
                sb_printf(b, "[_%u]", (unsigned)pr->key);
            break;
        case PJ_DEREF:
            sb_puts(b, ".*");
            break;
        case PJ_DOWNCAST:
            sb_printf(b, "#v%u", (unsigned)pr->idx);
            break;
        default:
            sb_putc(b, '?');
            break;
        }
    }
}

static void explain_origin(Sb *b, const SirOrigin *org) {
    if (!org) {
        sb_puts(b, "@0:0#-");
        return;
    }
    sb_printf(b, "@%u:%u#%u", (unsigned)org->pos.file,
              (unsigned)org->pos.off, (unsigned)org->hir);
    if (org->defer != SIR_NONE)
        sb_printf(b, "^d%u", (unsigned)org->defer);
    if (org->edge != 0)
        sb_printf(b, "/e%u", (unsigned)org->edge);
}

static void explain_body(Sb *b, const SirBody *body) {
    uint32_t i;

    if (!body)
        return;
    for (i = 0; i < body->nblocks; i++) {
        const SirBlockData *bd = &body->blocks[i];
        uint32_t j;

        for (j = 0; j < bd->nstmt; j++) {
            const SirStmt *s = &bd->stmt[j];
            unsigned pt;

            if (s->kind != ST_DROP)
                continue;
            pt = bd->first == SIR_NONE ? 0u : bd->first + j;
            sb_puts(b, "drop ");
            sb_puts(b, explain_drop_word(s->u.drop.dk));
            sb_putc(b, ' ');
            explain_place(b, &s->u.drop.place);
            sb_puts(b, " in ");
            explain_name(b, body->name);
            sb_printf(b, " P%u ", pt);
            explain_origin(b, &s->org);
            sb_putc(b, '\n');
        }
    }
    for (i = 0; i < body->nclosures; i++) {
        if (body->closures && body->closures[i])
            explain_body(b, body->closures[i]);
    }
}

void explain_drops(FILE *out, const SirBody *b) {
    Sb sb;

    if (!out || !b)
        return;
    sb_init(&sb);
    explain_body(&sb, b);
    if (sb.p && sb.n)
        (void)fwrite(sb.p, 1, sb.n, out);
    sb_free(&sb);
}
