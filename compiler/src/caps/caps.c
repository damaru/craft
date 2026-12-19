#include "caps.h"

#include <string.h>

static const char *const k_cap_names[CAP_COUNT] = {
    "thread",
    "os",
    "fs",
    "proc",
    "net",
    "time",
    "gc",
    "math",
    "c_setjmp",
    "c_stdio",
    "c_stdlib",
    "c_time"
};

const char *cap_name(Cap c) {
    if ((unsigned)c >= (unsigned)CAP_COUNT)
        return "none";
    return k_cap_names[c];
}

bool cap_parse(const char *s, size_t n, Cap *out) {
    unsigned i;

    if (!s)
        return false;
    for (i = 0; i < (unsigned)CAP_COUNT; i++) {
        size_t len = strlen(k_cap_names[i]);
        if (len == n && memcmp(s, k_cap_names[i], n) == 0) {
            if (out)
                *out = (Cap)i;
            return true;
        }
    }
    return false;
}

CapSet caps_selected(const TargetCfg *cfg) {
    CapSet cs = CAPB(CAP_THREAD) | CAPB(CAP_MATH);

    if (!cfg)
        return cs;
    if (cfg->os_binding != BIND_NONE)
        cs |= CAPS_FAMILIES;
    if (cfg->gc_binding != BIND_NONE)
        cs |= CAPB(CAP_GC);
    if (cfg->c_setjmp)
        cs |= CAPB(CAP_C_SETJMP);
    if (cfg->c_stdio)
        cs |= CAPB(CAP_C_STDIO);
    if (cfg->c_stdlib)
        cs |= CAPB(CAP_C_STDLIB);
    if (cfg->c_time)
        cs |= CAPB(CAP_C_TIME);
    return cs;
}
