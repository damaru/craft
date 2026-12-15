#!/bin/sh
# cinclude-funcs: function prototypes and the preprocessor settings that
# select what a header declares (Q65, Q67, Q86).
#
# funcs.h shows the prototype mapping:
#   printf_like   variadic: the trailing `...` is kept in the signature;
#   fill          `const char *` is `ptr(const c_char)`; C99 `restrict`
#                 is dropped (there is no SafeC spelling for it);
#   apply         a function-pointer parameter is untranslated;
#   sum4          an array parameter is a pointer (`ptr(c_int)`);
#   mode_fn, ll_fn, cint_fn   mode attributes, `__extension__` and a
#                 qualified typedef map to the type they fix;
#   mode_var      an extern variable;
#   twice         a `static inline` body is skipped while the function is
#                 still declared;
#   free          a prelude name is a prelude-skip, not an unqualified
#                 import (Q86).
#
# The `-D`/`-U`/`-I` sections use preproc.h and a temporary header:
#   default        cinc_plain, cinc_present, cinc_use;
#   -D             CINC_WITH_EXTRA and CINC_LEVEL=2 select cinc_extra and
#                  cinc_high instead of cinc_plain;
#   -D then -U     CINC_WITH_EXTRA undefined again selects cinc_plain;
#   -D skip        CINC_SKIP_THIS removes cinc_present;
#   -I             a <dep.h> include resolves only with the directory given
#                  as -I (the run without -I is asserted to fail).
#
# The records are selected by name and normalised (paths and the time
# column stripped, sorted), so the golden does not depend on the host's
# preprocessor dump order.
set -eu
. "$(dirname "$0")/lib.sh"

sc_need_cinctool
INC=$SC_ROOT/tests/cinclude/inc
HERE=$(cd "$(dirname "$0")" && pwd)
GOLDEN=$HERE/cinclude/funcs.txt
TMP=$(sc_scratch cinclude-funcs)
sc_trap_rm "$TMP"

mkdir -p "$TMP/inc"
printf 'int dep_fn(int);\n' >"$TMP/inc/dep.h"
printf '#include <dep.h>\nint top_fn(void);\n' >"$TMP/top.h"

# Without -I the angle-bracket include has no directory to come from.
if sc_cmd "$SC_TIMEOUT" "$(sc_cinctool)" "$TMP/top.h" --no-macros \
    >"$TMP/noinc.out" 2>"$TMP/noinc.err"; then
    printf 'FAIL cinclude-funcs: <dep.h> resolved without -I\n' >&2
    exit 1
fi

{
    sc_cinc_case '=== funcs.h' "$INC" "$INC/funcs.h" --no-macros
    sc_cinc_case '=== preproc.h default' "$INC" "$INC/preproc.h" --no-macros \
        --names=cinc_extra,cinc_plain,cinc_present,cinc_high,cinc_use
    sc_cinc_case '=== preproc.h -D CINC_WITH_EXTRA -D CINC_LEVEL=2' "$INC" \
        "$INC/preproc.h" --no-macros -DCINC_WITH_EXTRA -DCINC_LEVEL=2 \
        --names=cinc_extra,cinc_plain,cinc_present,cinc_high,cinc_use
    sc_cinc_case '=== preproc.h -D CINC_WITH_EXTRA -U CINC_WITH_EXTRA' "$INC" \
        "$INC/preproc.h" --no-macros -DCINC_WITH_EXTRA -UCINC_WITH_EXTRA \
        --names=cinc_extra,cinc_plain,cinc_present,cinc_high,cinc_use
    sc_cinc_case '=== preproc.h -D CINC_SKIP_THIS' "$INC" \
        "$INC/preproc.h" --no-macros -DCINC_SKIP_THIS \
        --names=cinc_extra,cinc_plain,cinc_present,cinc_high,cinc_use
    sc_cinc_case '=== -I include' "$TMP" "$TMP/top.h" --no-macros \
        -I "$TMP/inc" --names=dep_fn,top_fn
} >"$TMP/got"

sc_cinc_golden "$TMP/got" "$GOLDEN" cinclude-funcs
