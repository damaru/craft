#include "ldmsg.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "base/codes.h"

static char *dup_strn(const char *s, size_t n) {
    char *p = xmalloc(n + 1);

    memcpy(p, s, n);
    p[n] = '\0';
    return p;
}

static bool has_word(const char *text, const char *w) {
    return text && w && strstr(text, w) != NULL;
}

static char *extract_quoted(const char *p) {
    const char *start, *end;
    char q = 0, close;

    if (!p)
        return NULL;
    while (*p && *p != '\'' && *p != '"' && *p != '`' && *p != ' ')
        p++;
    if (!*p)
        return NULL;
    if (*p == ' ')
        return NULL;
    q = *p;
    close = q == '`' ? '\'' : q;
    start = ++p;
    end = strchr(start, close);
    if (!end && close != q)
        end = strchr(start, q);
    if (!end || end == start)
        return NULL;
    return dup_strn(start, (size_t)(end - start));
}

/* Extract the symbol named by the common linker diagnostics. */
static char *extract_symbol(const char *text) {
    static const char *const phrases[] = {
        "multiple definition of ",
        "duplicate symbol: ",
        "duplicate symbol ",
        "redefinition of ",
        "already defined:",
        "undefined reference to ",
        "undefined symbol: ",
        "Undefined symbols for architecture"
    };
    size_t i;

    if (!text)
        return NULL;
    for (i = 0; i < sizeof phrases / sizeof phrases[0]; i++) {
        const char *p = strstr(text, phrases[i]);

        if (!p)
            continue;
        p += strlen(phrases[i]);
        while (*p == ' ')
            p++;
        if (strcmp(phrases[i], "Undefined symbols for architecture") == 0) {
            const char *q = strpbrk(p, "\"'`");

            if (q)
                return extract_quoted(q);
            return NULL;
        }
        {
            char *s = extract_quoted(p);

            if (s)
                return s;
        }
        /* ld (Apple) prints `duplicate symbol _foo in:` or `_foo` alone. */
        if (isalpha((unsigned char)*p) || *p == '_') {
            const char *q = p;

            while (isalnum((unsigned char)*q) || *q == '_' || *q == '$' ||
                   *q == '.' || *q == ':')
                q++;
            if (q > p)
                return dup_strn(p, (size_t)(q - p));
        }
    }
    return NULL;
}

static bool looks_undefined(const char *text) {
    return has_word(text, "undefined") || has_word(text, "Undefined") ||
           has_word(text, "unresolved") || has_word(text, "not found") ||
           has_word(text, "No such file");
}

/* Find a binding ABI marker mentioned anywhere in the linker text, with or
   without the Mach-O leading underscore. */
static char *find_abi_marker(const char *text) {
    const char *p = text;

    if (!text)
        return NULL;
    while ((p = strstr(p, "sc_")) != NULL) {
        const char *q, *e;

        if (p > text && (isalnum((unsigned char)p[-1]) || p[-1] == '_')) {
            bool macho = p[-1] == '_' &&
                         (p - 1 == text ||
                          !(isalnum((unsigned char)p[-2]) || p[-2] == '_'));

            if (!macho) {
                p += 3;
                continue;
            }
        }
        q = p + 3;
        while (isalnum((unsigned char)*q) || *q == '_')
            q++;
        e = q;
        /* Find `_abi_` inside the identifier and keep through its digits. */
        {
            const char *a = p + 3;
            bool found = false;

            while (a + 5 < q) {
                if (memcmp(a, "_abi_", 5) == 0) {
                    const char *d = a + 5;

                    if (isdigit((unsigned char)*d)) {
                        while (d < q && isdigit((unsigned char)*d))
                            d++;
                        e = d;
                        found = true;
                        break;
                    }
                }
                a++;
            }
            if (found)
                return dup_strn(p, (size_t)(e - p));
        }
        p += 3;
    }
    return NULL;
}

LdMsgKind ldmsg_classify(const char *text, char **symbol) {
    static const char *const hooks[] = {
        "sc_platform_trap", "sc_platform_abort", "sc_platform_entropy"
    };
    size_t i;
    char *sym;

    if (symbol)
        *symbol = NULL;
    if (!text || !*text)
        return LDMSG_OTHER;

    sym = extract_symbol(text);
    if (has_word(text, "multiple definition") ||
        has_word(text, "duplicate symbol") ||
        has_word(text, "redefinition of") ||
        has_word(text, "already defined")) {
        if (symbol)
            *symbol = sym ? sym : dup_strn("", 0);
        else
            free(sym);
        return LDMSG_DUPLICATE;
    }

    if (looks_undefined(text)) {
        for (i = 0; i < sizeof hooks / sizeof hooks[0]; i++) {
            if (has_word(text, hooks[i])) {
                free(sym);
                if (symbol)
                    *symbol = dup_strn(hooks[i], strlen(hooks[i]));
                return LDMSG_PLATFORM_HOOK;
            }
        }
        {
            char *abi = find_abi_marker(text);

            if (abi) {
                free(sym);
                if (symbol)
                    *symbol = abi;
                else
                    free(abi);
                return LDMSG_ABI;
            }
        }
        if (sym) {
            if (symbol)
                *symbol = sym;
            else
                free(sym);
            return LDMSG_UNRESOLVED;
        }
    }
    {
        char *abi = find_abi_marker(text);

        if (abi) {
            free(sym);
            if (symbol)
                *symbol = abi;
            else
                free(abi);
            return LDMSG_ABI;
        }
    }
    free(sym);
    return LDMSG_OTHER;
}

int ldmsg_report(Diags *d, const char *text, const char *target) {
    char *sym = NULL;
    LdMsgKind kind;
    const char *tgt = target && *target ? target : "target";
    const char *s;
    DiagId did;
    char *fallback = NULL;
    int code = 0;

    if (!d)
        return 0;
    if (!text)
        text = "";
    kind = ldmsg_classify(text, &sym);
    if (sym && !*sym) {
        free(sym);
        sym = NULL;
    }
    s = sym ? sym : "";
    switch (kind) {
    case LDMSG_PLATFORM_HOOK:
        did = diag_add(d, SEV_ERROR, E_406, (Pos){ 0, 0 },
                       "link failed: missing platform hook '%s' on target %s%s",
                       s, tgt,
                       " (a freestanding program must define sc_platform_trap "
                       "and sc_platform_abort)");
        code = E_406;
        break;
    case LDMSG_ABI:
        did = diag_add(d, SEV_ERROR, E_406, (Pos){ 0, 0 },
                       "link failed: binding ABI marker '%s' is missing or "
                       "mismatched on target %s", s, tgt);
        code = E_406;
        break;
    case LDMSG_DUPLICATE:
        did = diag_add(d, SEV_ERROR, E_406, (Pos){ 0, 0 },
                       "link failed: duplicate external symbol '%s' on target %s",
                       s, tgt);
        code = E_406;
        break;
    case LDMSG_UNRESOLVED:
        did = diag_add(d, SEV_ERROR, E_406, (Pos){ 0, 0 },
                       "link failed: unresolved symbol '%s' on target %s", s, tgt);
        code = E_406;
        break;
    default:
        fallback = dup_strn(text[0] ? text : "linker failed", strlen(text[0] ? text : "linker failed"));
        did = diag_add(d, SEV_ERROR, E_406, (Pos){ 0, 0 },
                       "link failed on target %s: %s", tgt, fallback);
        free(fallback);
        code = E_406;
        break;
    }
    if (text[0] != '\0')
        diag_note(d, did, (Pos){ 0, 0 }, "%s", text);
    free(sym);
    return code;
}
