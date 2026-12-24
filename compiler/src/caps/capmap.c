#include "caps.h"

#include <string.h>

#include "sir/intrin.h"

static bool has_prefix(const char *s, const char *pfx) {
    size_t n = strlen(pfx);
    return strncmp(s, pfx, n) == 0;
}

static bool in_list(const char *s, const char *const *list, size_t n) {
    size_t i;

    for (i = 0; i < n; i++)
        if (strcmp(s, list[i]) == 0)
            return true;
    return false;
}

static const char *const k_libc_setjmp[] = {
    "setjmp", "longjmp", "_setjmp", "_longjmp", "sigsetjmp", "siglongjmp"
};

static const char *const k_libc_stdio[] = {
    "printf", "fprintf", "vprintf", "vfprintf", "puts", "fputs",
    "putchar", "fputc", "putc", "getchar", "fgetc", "getc", "ungetc",
    "fgets", "fread", "fwrite", "fopen", "freopen", "fclose", "fflush",
    "fseek", "ftell", "fgetpos", "fsetpos", "rewind", "feof", "ferror",
    "clearerr", "perror", "remove", "rename", "tmpfile", "tmpnam",
    "scanf", "fscanf", "vscanf", "vfscanf", "setbuf", "setvbuf"
};

static const char *const k_libc_stdlib[] = {
    "exit", "_Exit", "abort", "system", "atexit", "at_quick_exit",
    "quick_exit", "getenv"
};

static const char *const k_libc_time[] = {
    "clock", "time", "difftime", "mktime", "gmtime", "localtime",
    "asctime", "ctime", "strftime", "timespec_get"
};
static const char *const k_libc_math[] = {
    "sin", "cos", "tan", "asin", "acos", "atan", "atan2",
    "sinh", "cosh", "tanh", "asinh", "acosh", "atanh",
    "exp", "exp2", "expm1", "log", "log2", "log10", "log1p",
    "pow", "cbrt", "hypot", "sqrt", "fabs", "copysign",
    "floor", "ceil", "trunc", "round", "nearbyint",
    "fmod", "fmin", "fmax", "fma", "ldexp", "frexp", "modf",
    "sinf", "cosf", "tanf", "asinf", "acosf", "atanf", "atan2f",
    "sinhf", "coshf", "tanhf", "asinhf", "acoshf", "atanhf",
    "expf", "exp2f", "expm1f", "logf", "log2f", "log10f", "log1pf",
    "powf", "cbrtf", "hypotf", "sqrtf", "fabsf", "copysignf",
    "floorf", "ceilf", "truncf", "roundf", "nearbyintf",
    "fmodf", "fminf", "fmaxf", "fmaf", "ldexpf", "frexpf", "modff"
};

Cap capmap_leaf(const char *cname) {
    if (!cname || !cname[0])
        return CAP_COUNT;

    /* the language binding prefixes (spec/bindings.md §1.4, §2.4). */
    if (has_prefix(cname, "sc_os_") || has_prefix(cname, "sc_env_") ||
        has_prefix(cname, "sc_sig_") || has_prefix(cname, "sc_stdio_") ||
        has_prefix(cname, "sc_poll_"))
        return CAP_OS;
    if (has_prefix(cname, "sc_fs_"))
        return CAP_FS;
    if (has_prefix(cname, "sc_proc_"))
        return CAP_PROC;
    if (has_prefix(cname, "sc_net_"))
        return CAP_NET;
    if (has_prefix(cname, "sc_time_"))
        return CAP_TIME;
    if (has_prefix(cname, "sc_gc_") || has_prefix(cname, "sc_dyn_") || has_prefix(cname, "sc_json_"))
        return CAP_GC;
    if (has_prefix(cname, "sc_math_"))
        return CAP_MATH;
    if (has_prefix(cname, "sc_thread_") || has_prefix(cname, "sc_scope_") ||
        has_prefix(cname, "sc_task_") || has_prefix(cname, "sc_mutex_") ||
        has_prefix(cname, "sc_rwlock_") || has_prefix(cname, "sc_cond_") ||
        has_prefix(cname, "sc_chan_") || has_prefix(cname, "sc_atomic_") ||
        strcmp(cname, "sc_select") == 0 || strcmp(cname, "sc_sleep") == 0 ||
        strcmp(cname, "sc_checkpoint") == 0)
        return CAP_THREAD;

    /* Exact C standard library tables. */
    if (in_list(cname, k_libc_setjmp, sizeof k_libc_setjmp / sizeof k_libc_setjmp[0]))
        return CAP_C_SETJMP;
    if (in_list(cname, k_libc_stdio, sizeof k_libc_stdio / sizeof k_libc_stdio[0]))
        return CAP_C_STDIO;
    if (in_list(cname, k_libc_stdlib, sizeof k_libc_stdlib / sizeof k_libc_stdlib[0]))
        return CAP_C_STDLIB;
    if (in_list(cname, k_libc_time, sizeof k_libc_time / sizeof k_libc_time[0]))
        return CAP_C_TIME;
    if (in_list(cname, k_libc_math, sizeof k_libc_math / sizeof k_libc_math[0]))
        return CAP_MATH;

    return CAP_COUNT;
}

CapSet capmap_intrinsic(uint16_t intrin_id) {
    switch ((IntrinId)intrin_id) {
    case IN_GC_NEW:
    case IN_GC_ZEROED:
    case IN_GC_TRY_NEW:
    case IN_GC_FROM_BOX:
        return CAPB(CAP_GC);
    case IN_SETJMP:
    case IN_LONGJMP:
        return CAPB(CAP_C_SETJMP);
    case IN_SCOPE_ENTER:
    case IN_SCOPE_BARRIER:
    case IN_SCOPE_TAKE_ERR:
    case IN_TASK_START:
    case IN_TASK_JOIN:
    case IN_TASK_CANCEL:
    case IN_SLEEP:
    case IN_CHECKPOINT:
    case IN_SELECT:
        return CAPB(CAP_THREAD);
    default:
        return 0;
    }
}
