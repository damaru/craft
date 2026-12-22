#!/bin/sh
# Header check for libcraft (compiler/docs/runtime.md §4).
#
# Checks every public runtime/include header and every binding conf header:
#   - each compiles alone under -std=c99 -pedantic -Werror;
#   - every #include is <stddef.h>, <stdint.h> or a "craft_*.h" header;
#   - every declared name starts with sc_ or SC_.
#
# Locates the compiler directory from this script so it works both from
# compiler/ (as the test-rt-core rule runs it) and from the repository root.

set -u
LC_ALL=C
export LC_ALL

HERE=$(CDPATH= cd "$(dirname "$0")" && pwd) || exit 2
COMPILER=$(CDPATH= cd "$HERE/../.." && pwd) || exit 2
CC=${CC:-cc}

TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-hdrcheck.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

rc=0

cat >"$TMP/namecheck.awk" <<'AWK'
# Rejects forbidden includes and declared names that do not start with sc_ or SC_.
# Only top-level names are checked: macros, tags, typedef names, enumerators,
# functions and variables.  Struct and union members and parameters are not
# interface names.

function is_ident(s) {
    return s ~ /^[A-Za-z_][A-Za-z0-9_]*$/
}

function bad_name(kind, name, ln) {
    if (name !~ /^(sc_|SC_)/) {
        printf "%s:%d: %s name does not start with sc_ or SC_: %s\n", FILENAME, ln, kind, name > "/dev/stderr"
        fail = 1
    }
}

function reset_chunk() {
    nt = 0
    has_brace = 0
    has_paren = 0
    has_typedef = 0
    line0 = 0
}

function finish_chunk(   i, j, found, name, kind, seg_start) {
    if (nt == 0)
        return

    # Tags of struct, union and enum declarations.
    for (i = 1; i <= nt; i++) {
        if ((tok_arr[i] == "struct" || tok_arr[i] == "union" || tok_arr[i] == "enum") &&
            i + 1 <= nt && is_ident(tok_arr[i + 1])) {
            bad_name("tag", tok_arr[i + 1], line0)
        }
    }

    found = 0
    if (tok_arr[1] == "typedef") {
        # Function pointer typedef: typedef R (*name)(...);
        for (i = 1; i + 2 <= nt; i++) {
            if (tok_arr[i] == "(" && tok_arr[i + 1] == "*" && is_ident(tok_arr[i + 2])) {
                bad_name("typedef", tok_arr[i + 2], line0)
                found = 1
                break
            }
        }
        if (!found) {
            for (i = nt; i >= 1; i--) {
                if (is_ident(tok_arr[i]) && tok_arr[i] != "typedef") {
                    bad_name("typedef", tok_arr[i], line0)
                    found = 1
                    break
                }
            }
        }
    } else {
        # A function declarator has a top-level '('; the name is the identifier
        # immediately before it.  Otherwise it is a variable declaration.
        for (i = 1; i <= nt; i++) {
            if (tok_arr[i] == "(") {
                for (j = i - 1; j >= 1; j--) {
                    if (is_ident(tok_arr[j]) && tok_arr[j] != "typedef") {
                        bad_name("function", tok_arr[j], line0)
                        found = 1
                        break
                    }
                }
                break
            }
        }
        if (!found) {
            # Variable declarators separated by top-level commas.  A bare
            # struct/union/enum tag declaration has no variable.
            seg_start = 1
            for (i = 1; i <= nt + 1; i++) {
                if (i == nt + 1 || tok_arr[i] == ",") {
                    if (!(seg_start == 1 && i == nt + 1 && nt <= 2 &&
                          (tok_arr[1] == "struct" || tok_arr[1] == "union" ||
                           tok_arr[1] == "enum"))) {
                        for (j = i - 1; j >= seg_start; j--) {
                            if (is_ident(tok_arr[j])) {
                                bad_name("variable", tok_arr[j], line0)
                                found = 1
                                break
                            }
                        }
                    }
                    seg_start = i + 1
                }
            }
        }
    }

    reset_chunk()
}

function token(tok,   p) {
    if (tok == "{") {
        if (depth == 0) {
            has_brace = 1
            if (pending_enum)
                enum_depth = 1
        }
        depth++
        if (depth == 1 && enum_depth == 1)
            enum_expect = 1
        return
    }
    if (tok == "}") {
        depth--
        if (depth == 0) {
            if (enum_depth == 1) {
                enum_depth = 0
                enum_expect = 0
                pending_enum = 0
            }
            # A function definition ends at its closing brace, not a semicolon.
            if (has_paren && !has_typedef)
                finish_chunk()
        }
        return
    }
    if (depth > 0) {
        if (enum_depth == 1 && depth == 1) {
            if (tok == ",")
                enum_expect = 1
            else if (enum_expect && is_ident(tok)) {
                bad_name("enumerator", tok, NR)
                enum_expect = 0
            }
        }
        return
    }
    if (tok == ";") {
        finish_chunk()
        return
    }
    if (nt == 0)
        line0 = NR
    if (tok == "typedef")
        has_typedef = 1
    if (tok == "(")
        has_paren = 1
    if (tok == "enum")
        pending_enum = 1
    else if (tok == "struct" || tok == "union")
        pending_enum = 0
    tok_arr[++nt] = tok
}

BEGIN {
    in_block = 0
    pp_cont = 0
    depth = 0
    nt = 0
    enum_depth = 0
    enum_expect = 0
    pending_enum = 0
    fail = 0
    reset_chunk()
}

{
    line = $0
    out = ""
    len = length(line)
    in_str = 0
    i = 1
    while (i <= len) {
        c = substr(line, i, 1)
        c2 = substr(line, i, 2)
        if (in_block) {
            if (c2 == "*/") {
                in_block = 0
                i += 2
            } else {
                i++
            }
            continue
        }
        if (in_str) {
            out = out c
            if (c == "\\") {
                i++
                if (i <= len)
                    out = out substr(line, i, 1)
            } else if (c == "\"") {
                in_str = 0
            }
            i++
            continue
        }
        if (c2 == "/*") {
            in_block = 1
            i += 2
            continue
        }
        if (c2 == "//")
            break
        if (c == "\"")
            in_str = 1
        out = out c
        i++
    }

    if (pp_cont) {
        if (out !~ /\\[ \t]*$/)
            pp_cont = 0
        next
    }

    if (out ~ /^[ \t]*#/) {
        if (out ~ /^[ \t]*#[ \t]*define[ \t]*/) {
            rest = out
            sub(/^[ \t]*#[ \t]*define[ \t]+/, "", rest)
            if (match(rest, /^[A-Za-z_][A-Za-z0-9_]*/))
                bad_name("macro", substr(rest, 1, RLENGTH), NR)
            else {
                printf "%s:%d: malformed #define\n", FILENAME, NR > "/dev/stderr"
                fail = 1
            }
        } else if (out ~ /^[ \t]*#[ \t]*include[ \t]*/) {
            rest = out
            sub(/^[ \t]*#[ \t]*include[ \t]*/, "", rest)
            if (rest ~ /^<stddef\.h>/ || rest ~ /^<stdint\.h>/) {
                # allowed
            } else if (rest ~ /^"[^"]*craft_[A-Za-z0-9_]+\.h"/) {
                # allowed: another public craft header
            } else {
                printf "%s:%d: forbidden include: %s\n", FILENAME, NR, rest > "/dev/stderr"
                fail = 1
            }
        }
        if (out ~ /\\[ \t]*$/)
            pp_cont = 1
        next
    }

    pos = 1
    olen = length(out)
    while (pos <= olen) {
        rest = substr(out, pos)
        if (match(rest, /^[ \t]+/)) {
            pos += RLENGTH
            continue
        }
        if (match(rest, /^[A-Za-z_][A-Za-z0-9_]*/)) {
            token(substr(rest, 1, RLENGTH))
            pos += RLENGTH
            continue
        }
        if (match(rest, /^(==|!=|<=|>=|&&|\|\||->)/)) {
            pos += RLENGTH
            continue
        }
        token(substr(rest, 1, 1))
        pos++
    }
}

END {
    if (in_block) {
        printf "%s: unterminated block comment\n", FILENAME > "/dev/stderr"
        fail = 1
    }
    if (fail)
        exit 1
    exit 0
}
AWK

check_names() {
    h=$1
    if ! awk -f "$TMP/namecheck.awk" "$h"; then
        printf 'FAIL name/include check: %s\n' "${h#"$COMPILER"/}" >&2
        rc=1
    fi
}

compile_one() {
    hdr=$1
    label=$2
    shift 2
    base=$(basename "$hdr")
    printf '#include "%s"\nint sc_hdrcheck_dummy;\n' "$base" >"$TMP/inc.c"
    if "$CC" -std=c99 -pedantic -Werror -fsyntax-only "$@" "$TMP/inc.c" \
        >"$TMP/cc.out" 2>&1; then
        printf 'check %s\n' "$label"
    else
        printf 'FAIL compile %s\n' "$label" >&2
        sed 's/^/  /' "$TMP/cc.out" >&2
        rc=1
    fi
}

# Collect binding conf headers and their directories.
CONF_HDRS=$(find "$COMPILER/runtime" -type f -name 'craft_*_conf.h' | sort)
CONF_DIRS=""
for c in $CONF_HDRS; do
    d=$(dirname "$c")
    case " $CONF_DIRS " in
    *" $d "*) ;;
    *) CONF_DIRS="$CONF_DIRS $d" ;;
    esac
done

# Name and include rules apply to every public header and every conf header.
for h in "$COMPILER"/runtime/include/*.h; do
    [ -f "$h" ] || continue
    check_names "$h"
done
for h in $CONF_HDRS; do
    check_names "$h"
done

# Every public header compiles alone.  A header that includes a binding conf
# header is compiled against each binding directory that provides it (so
# craft_os.h is checked with both the posix and the stdc conf header).
for h in "$COMPILER"/runtime/include/*.h; do
    [ -f "$h" ] || continue
    rel=${h#"$COMPILER"/}
    dir=$(dirname "$h")
    confs=$(sed -n 's/^[[:space:]]*#[[:space:]]*include[[:space:]]*"\([^"]*_conf\.h\)".*/\1/p' "$h")
    if [ -z "$confs" ]; then
        compile_one "$h" "$rel" -I"$dir"
    else
        for conf in $confs; do
            found=0
            for d in $CONF_DIRS; do
                if [ -f "$d/$conf" ]; then
                    found=1
                    compile_one "$h" "$rel [${d#"$COMPILER"/}]" \
                        -I"$d" -I"$COMPILER/runtime/include"
                fi
            done
            if [ "$found" = 0 ]; then
                printf 'FAIL %s: no binding directory provides %s\n' "$rel" "$conf" >&2
                rc=1
            fi
        done
    fi
done

# Every conf header compiles alone.
for h in $CONF_HDRS; do
    rel=${h#"$COMPILER"/}
    d=$(dirname "$h")
    compile_one "$h" "$rel" -I"$d" -I"$COMPILER/runtime/include"
done

exit "$rc"
