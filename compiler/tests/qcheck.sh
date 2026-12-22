#!/bin/sh
# qcheck.sh — Q-row coverage and index (testing.md 14).
#
#   sh qcheck.sh              report covered / waived / untested rows
#   QINDEX=1 sh qcheck.sh     print "Qn: tests..." for covered rows
#   STRICT=1 DUE=Mk sh ...    fail on a row due at or before Mk with no test
#
# The row universe is tests/qrows.universe (the historical Q-row ids).  Coverage comes
# from "// q: Qn ..." headers in test areas; the due map and n/a waivers come
# from tests/qrows.d/*.txt, global waivers from tests/qrows.txt.

set -u

LIB=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$LIB/../.." && pwd)
SPEC=$REPO/spec/language.md
ROWS=$LIB/qrows.universe
DUE_DIR=$LIB/qrows.d
GLOBAL=$LIB/qrows.txt
STRICT=${STRICT:-0}
DUE=${DUE:-}

WORK=$(mktemp -d "${TMPDIR:-/tmp}/craft-qcheck.XXXXXX") || exit 2
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

[ -f "$SPEC" ] || { echo "qcheck: missing $SPEC" >&2; exit 2; }
[ -f "$ROWS" ] || { echo "qcheck: missing $ROWS" >&2; exit 2; }

# --- universe -----------------------------------------------------------

sort -u "$ROWS" >"$WORK/universe"
total=$(wc -l <"$WORK/universe" | tr -d ' ')
[ "$total" -gt 0 ] || { echo "qcheck: no rows found in $ROWS" >&2; exit 2; }

# --- coverage from test headers ----------------------------------------

: >"$WORK/covered"
for d in "$LIB"/*; do
    [ -d "$d" ] || continue
    area=$(basename "$d")
    case $area in unit|lib|runner|cli) continue ;; esac
    for f in "$d"/*.craft "$d"/*/*.craft; do
        [ -f "$f" ] || continue
        tname=$(basename "$f" .craft)
        case $f in */main.craft) tname=$(basename "$(dirname "$f")") ;; esac
        awk -f "$LIB/lib/hdr.awk" "$f" 2>/dev/null |
            awk -F'\t' -v t="$area/$tname" \
                '$1 == "q" { n = split($2, a, " "); for (i = 1; i <= n; i++) if (a[i] != "") print a[i] "\t" t }' \
                >>"$WORK/covered"
    done
done
sort -u "$WORK/covered" >"$WORK/covered.s"
cut -f1 "$WORK/covered.s" | sort -u >"$WORK/covered.rows"

# --- unknown header keys (warning only) ---------------------------------

: >"$WORK/keys"
for d in "$LIB"/*; do
    [ -d "$d" ] || continue
    area=$(basename "$d")
    case $area in unit|lib|runner|cli) continue ;; esac
    for f in "$d"/*.craft "$d"/*/*.craft; do
        [ -f "$f" ] || continue
        awk -f "$LIB/lib/hdr.awk" "$f" 2>/dev/null |
            awk -F'\t' -v f="$f" '{ print $1 "\t" f }'
    done
done | sort -u >"$WORK/keys"
while IFS='	' read -r k f; do
    case $k in
    expect|warn|note|run|args|stdin|exit|trap|timeout|flags|mode|dump|skip|xfail|requires|files|bindings|q) ;;
    proof|report) ;;
    grammar) ;;
    # A prose comment that happens to start with a capitalised word
    # (`// A box-ed closure ...`) is not a directive: directive keys are
    # lowercase.  A lowercase unknown key is still a warning, which is what
    # catches a mistyped `// expekt:`.
    [A-Z]*) ;;
    # A directive key never contains a space, so a comment with more than one
    # word before the colon is prose.
    *" "*) ;;
    *) printf 'qcheck: warning: unknown directive %s in %s\n' "$k" "$f" ;;
    esac
done <"$WORK/keys"

# --- due map and waivers ------------------------------------------------

: >"$WORK/due"
: >"$WORK/waived"
for f in "$GLOBAL" "$DUE_DIR"/*.txt; do
    [ -f "$f" ] || continue
    awk '
    $1 ~ /^Q(-P)?[0-9]+$/ && $2 == "due" && $3 ~ /^M[0-9]+$/ { print $1 "\t" substr($3, 2) }
    $1 ~ /^Q(-P)?[0-9]+$/ && $2 == "n/a" { print $1 "\t" }' "$f"
done >"$WORK/decl"
awk -F'\t' 'NF >= 2 && $2 != "" { print }' "$WORK/decl" >"$WORK/due"
awk -F'\t' '$2 == "" { print $1 }' "$WORK/decl" >"$WORK/waived"
sort -u "$WORK/waived" >"$WORK/waived.s"

awk -F'\t' '
{ if (!($1 in best) || $2 + 0 < best[$1] + 0) best[$1] = $2 }
END { for (r in best) print r "\t" best[r] }' "$WORK/due" | sort >"$WORK/due.earliest"

# --- unknown rows -------------------------------------------------------

bad=0
for f in "$WORK/covered.s" "$WORK/waived.s" "$WORK/due"; do
    [ -s "$f" ] || continue
    awk -F'\t' 'NR == FNR { u[$1] = 1; next } !($1 in u) { print $1 }' \
        "$WORK/universe" "$f"
done | sort -u >"$WORK/unknown"
if [ -s "$WORK/unknown" ]; then
    while IFS= read -r r; do
        printf 'qcheck: unknown row %s\n' "$r"
    done <"$WORK/unknown"
    bad=1
fi

# --- qindex -------------------------------------------------------------

if [ "${QINDEX:-0}" = 1 ]; then
    awk -F'\t' '
    { list[$1] = (($1 in list) ? list[$1] " " : "") $2 }
    END { for (r in list) print r ": " list[r] }' "$WORK/covered.s" | sort
    exit "$bad"
fi

# --- report -------------------------------------------------------------

covered=$(wc -l <"$WORK/covered.rows" | tr -d ' ')
waived=$(wc -l <"$WORK/waived.s" | tr -d ' ')

awk '
FILENAME == ARGV[1] { c[$1] = 1; next }
FILENAME == ARGV[2] { w[$1] = 1; next }
FILENAME == ARGV[3] { d[$1] = $2; next }
END {
    for (r in d) {
        if ((r in c) || (r in w)) continue
        printf "%s due M%s\n", r, d[r]
    }
}' "$WORK/covered.rows" "$WORK/waived.s" "$WORK/due.earliest" | sort >"$WORK/untested"

# rows that are neither covered, waived nor declared due are due at M10
awk '
FILENAME == ARGV[1] { u[$1] = 1; next }
FILENAME == ARGV[2] { c[$1] = 1; next }
FILENAME == ARGV[3] { w[$1] = 1; next }
FILENAME == ARGV[4] { d[$1] = 1; next }
END {
    for (r in u) {
        if ((r in c) || (r in w) || (r in d)) continue
        printf "%s due M10\n", r
    }
}' "$WORK/universe" "$WORK/covered.rows" "$WORK/waived.s" "$WORK/due.earliest" |
    sort >"$WORK/untested2"

# informational: §15.2 E codes with no err_ test
sed -n '/^### 15.2/,/^### 15.3/p' "$SPEC" |
    grep -oE '^\| *E[0-9]{3}' | sed 's/^| *//' | sort -u >"$WORK/codes"
: >"$WORK/tested"
for d in "$LIB"/*; do
    [ -d "$d" ] || continue
    area=$(basename "$d")
    case $area in unit|lib|runner|cli) continue ;; esac
    for f in "$d"/err_*.craft "$d"/err_*/main.craft; do
        [ -f "$f" ] || continue
        awk -f "$LIB/lib/hdr.awk" "$f" 2>/dev/null |
            awk -F'\t' '$1 == "expect" { print $2 }' |
            awk '{ print $1 }' | grep -E '^E[0-9]{3}$' || true
    done
done | sort -u >"$WORK/tested"
codes=$(wc -l <"$WORK/codes" | tr -d ' ')
missing=$(awk 'FILENAME == ARGV[1] { t[$1] = 1; next } !($1 in t)' "$WORK/tested" "$WORK/codes" |
    wc -l | tr -d ' ')
cat "$WORK/untested" "$WORK/untested2" | sort >"$WORK/untested.all"
untested=$(wc -l <"$WORK/untested.all" | tr -d ' ')

printf 'rows: %d total, %d covered, %d waived, %d untested\n' \
    "$total" "$covered" "$waived" "$untested"
printf 'codes: %s of %s §15.2 codes have no err_ test\n' "$missing" "$codes"
sed 's/^/  /' "$WORK/untested.all"

# --- strict gate --------------------------------------------------------

if [ "$STRICT" = 1 ] && [ -n "$DUE" ]; then
    want=${DUE#M}
    awk -v k="$want" '
    FILENAME == ARGV[1] { c[$1] = 1; next }
    FILENAME == ARGV[2] { w[$1] = 1; next }
    FILENAME == ARGV[3] { d[$1] = $2; next }
    END {
        for (r in d) {
            if (d[r] + 0 > k + 0) continue
            if ((r in c) || (r in w)) continue
            printf "qcheck: row %s is due at M%s and has no test\n", r, d[r]
            bad = 1
        }
        exit bad
    }' "$WORK/covered.rows" "$WORK/waived.s" "$WORK/due.earliest" || bad=1
fi

exit "$bad"
