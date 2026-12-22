#!/bin/sh
# cinclude-system: selected names of five C99 standard headers through the
# cinclude translator, checked by name so a libc's own declarations and
# numbering do not matter.  Only verdicts and types the spec fixes are
# asserted (Q65, Q67, Q69, Q74, Q86):
#   stdlib.h  size_t maps to usize; malloc is `(usize) -> ptr(void)`; free
#             is a prelude-skip (Q86);
#   stdio.h   FILE is an opaque foreign type; printf is variadic over
#             `ptr const c_char` and returns c_int; fopen returns ptr(FILE);
#             EOF is the integer constant -1 (Q67);
#   stdint.h  int32_t maps to i32, uint64_t to u64 (and neither is
#             untranslated); intptr_t is a typedef alias; INT32_MAX/INT32_MIN
#             are integer constants (Q67);
#   limits.h  INT_MAX, INT_MIN and CHAR_BIT are integer constants of c_int,
#             LONG_MAX of c_long;
#   errno.h   errno is not translated (Q67, Q161), while the C99 error
#             numbers EDOM and ERANGE are integer constants of c_int.
# The full transcript is not compared: how many records a header has and
# which other names it declares belong to the libc.
set -eu
. "$(dirname "$0")/lib.sh"

sc_need_cinctool
TOOL=$(sc_cinctool)
TMP=$(sc_scratch cinclude-system)
sc_trap_rm "$TMP"

fail() { printf 'FAIL cinclude-system: %s\n' "$*" >&2; exit 1; }

run_hdr() { # run_hdr KEY HEADER NAMES
    _rc=0
    sc_cmd "$SC_TIMEOUT" "$TOOL" "$2" --names="$3" \
        >"$TMP/$1.out" 2>"$TMP/$1.err" || _rc=$?
    [ "$_rc" -eq 0 ] ||
        fail "$1: cinctool exited $_rc: $(tail -n 1 "$TMP/$1.err")"
}

want() { # want KEY REGEX WHAT
    grep -E -q "$2" "$TMP/$1.out" || fail "$1: no $3 (wanted /$2/)"
}

deny() { # deny KEY REGEX WHAT
    if grep -E -q "$2" "$TMP/$1.out"; then
        fail "$1: unexpected $3 (matched /$2/)"
    fi
}

# --- stdlib.h -----------------------------------------------------------

run_hdr stdlib '<stdlib.h>' malloc,free,size_t
want stdlib '^decl kind=typedef name=size_t .* craft="usize"' 'size_t -> usize'
want stdlib '^xlate kind=fn name=malloc .*: usize\) -> ptr\(void\)" cname=malloc$' \
    'malloc signature'
want stdlib '^prelude-skip kind=fn name=free ' 'free as a prelude-skip'

# --- stdio.h ------------------------------------------------------------

run_hdr stdio '<stdio.h>' printf,fopen,FILE,EOF
want stdio '^xlate kind=type name=FILE craft="FILE"$' 'FILE as an opaque type'
want stdio '^xlate kind=fn name=printf .*: ptr\(const c_char\), \.\.\.\) -> c_int" cname=printf$' \
    'printf variadic signature'
want stdio '^xlate kind=fn name=fopen .*\) -> ptr\(FILE\)" cname=fopen$' \
    'fopen result ptr(FILE)'
want stdio '^xlate kind=const name=EOF craft="c_int" value=-1$' 'EOF = -1'
deny stdio '^untranslated .*name=EOF ' 'untranslated EOF'

# --- stdint.h -----------------------------------------------------------

run_hdr stdint '<stdint.h>' int32_t,uint64_t,intptr_t,INT32_MAX,INT32_MIN
want stdint '^decl kind=typedef name=int32_t .* craft="i32"' 'int32_t -> i32'
want stdint '^decl kind=typedef name=uint64_t .* craft="u64"' 'uint64_t -> u64'
deny stdint '^untranslated .*name=int32_t ' 'untranslated int32_t'
deny stdint '^untranslated .*name=uint64_t ' 'untranslated uint64_t'
want stdint '^xlate kind=alias name=intptr_t craft="[a-z0-9_]+"$' 'intptr_t alias'
want stdint '^xlate kind=const name=INT32_MAX craft="c_int" value=2147483647$' \
    'INT32_MAX = 2147483647'
want stdint '^xlate kind=const name=INT32_MIN craft="c_int" value=-2147483648$' \
    'INT32_MIN = -2147483648'

# --- limits.h -----------------------------------------------------------

run_hdr limits '<limits.h>' INT_MAX,INT_MIN,CHAR_BIT,LONG_MAX
want limits '^xlate kind=const name=INT_MAX craft="c_int" value=2147483647$' \
    'INT_MAX = 2147483647'
want limits '^xlate kind=const name=INT_MIN craft="c_int" value=-2147483648$' \
    'INT_MIN = -2147483648'
want limits '^xlate kind=const name=CHAR_BIT craft="c_int" value=8$' \
    'CHAR_BIT = 8'
want limits '^xlate kind=const name=LONG_MAX craft="c_long" value=-?[0-9]+$' \
    'LONG_MAX as c_long'
deny limits '^untranslated .*name=INT_MAX ' 'untranslated INT_MAX'

# --- errno.h ------------------------------------------------------------

run_hdr errno '<errno.h>' errno,EDOM,ERANGE
want errno '^untranslated kind=macro name=errno ' 'errno untranslated'
deny errno '^xlate .*name=errno ' 'translated errno'
want errno '^xlate kind=const name=EDOM craft="c_int" value=-?[0-9]+$' \
    'EDOM as c_int'
want errno '^xlate kind=const name=ERANGE craft="c_int" value=-?[0-9]+$' \
    'ERANGE as c_int'
deny errno '^untranslated .*name=EDOM ' 'untranslated EDOM'
deny errno '^untranslated .*name=ERANGE ' 'untranslated ERANGE'

printf 'cinclude-system: ok\n'
