#include "tok.h"

#include <string.h>

#include "ast_priv.h"

const char *kw_name(Kw k) {
    switch (k) {
#define X(e, s) case e: return s;
    KEYWORDS(X)
#undef X
    default: return "";
    }
}

const char *punct_name(Punct p) {
    switch (p) {
#define X(e, s) case e: return s;
    PUNCTS(X)
#undef X
    default: return "";
    }
}

Kw kw_lookup(const char *s, size_t n) {
    size_t lo = 0, hi = KW_COUNT;

    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        const char *name = kw_name((Kw)mid);
        int cmp = strncmp(s, name, n);

        if (cmp == 0 && name[n] == 0)
            return (Kw)mid;
        if (cmp < 0)
            hi = mid;
        else
            lo = mid + 1;
    }
    return KW_NONE;
}

void words_init(Interner *in, Words *w) {
#define W(field, text) w->field = intern(in, text, sizeof text - 1)
    W(requirement, "requirement");
    W(satisfy, "satisfy");
    W(law, "law");
    W(theorem, "theorem");
    W(comptime, "comptime");
    W(macro, "macro");
    W(requires, "requires");
    W(ensures, "ensures");
    W(by, "by");
    W(old, "old");
    W(decreases, "decreases");
    W(where, "where");
    W(timeout, "timeout");
    W(pragma, "pragma");
    W(lifetime, "lifetime");
    W(exists, "exists");
    W(forall, "forall");
    W(diverges, "diverges");
    W(select, "select");
    W(cancelled, "cancelled");
    W(list, "list");
    W(map, "map");
    W(proof, "proof");
    W(assume, "assume");
    W(check, "check");
    W(all, "all");
    W(sample, "sample");
    W(dynamic, "dynamic");
#undef W
}
