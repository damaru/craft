#!/bin/sh
# gen_laws.sh - generate prelude/laws.craft from tools/laws.tab.
#
#   sh tools/gen_laws.sh > prelude/laws.craft
#   sh tools/gen_laws.sh | diff - prelude/laws.craft
#
# prelude/laws.craft is generated and committed: the trusted list of prelude
# assumptions of rules.md B.9 is tools/laws.tab, and M7 changes a mode or adds a
# proof by editing that table and regenerating, never by editing the .sc file.
# tools/check_prelude.sh (M4p P09) regenerates and diffs it, and
# tests/unit/test_prelude_fresh.c runs that script.
#
# Table rows, tab separated:
#
#   reqdecl   open "pub protocol <sig> <body> {"
#   reqlaw    "    law <name>(<sig>) -> <body>;"          (no by clause, B.3)
#   satdecl   open "implement <sig> <body> {"
#   satlaw    "    law <name> by <discharge>;"
#   freelaw   "law <name>(<sig>) -> <body> by <discharge>;"
#
# A row whose flags column is "blocked" is emitted as a comment carrying its
# canonical text: spec/grammar.md §2.9 makes a law's proposition an expression
# (prop_expr = expr) while rules.md B.1 defines the implication "(P) -> Q" as a
# type, so the curried implications cannot be written yet.  The implementation
# lines of a blocked protocol law are blocked with it, because an implementation
# may line only the laws its protocol has.

set -eu

tab=$(dirname "$0")/laws.tab
if [ ! -f "$tab" ]; then
    echo "gen_laws.sh: $tab: not found" >&2
    exit 1
fi

cat <<'EOF'
// Craft prelude, unit 8 of 9: the trusted list of prelude assumptions
// (rules.md B.9, decision R3-3).
//
// GENERATED FILE - do not edit.  It is written by tools/gen_laws.sh from
// tools/laws.tab, which is the single list: change the table and regenerate.
//
//     sh tools/gen_laws.sh > prelude/laws.craft
//     sh tools/gen_laws.sh | diff - prelude/laws.craft
//
// Everything in the prelude that states a law is here and nowhere else: the
// total requirements Eq and Ord with the laws of generics.md §4, the law lines
// of every Eq and Ord implementation the prelude gives (with the mode that
// discharges each), and the B.9 entries on primitive arithmetic.  No other
// prelude file and no compiler table states a law, and adding, removing or
// changing an entry is a change to the trusted base that needs review.
//
// Modes (rules.md B.9, B.2): an entry over at most 2^20 values is by
// test(all()), anything wider is by assume with the spec section that makes it
// true; all() above 2^20 values is an error, so a two-parameter law is tested
// only at 8 bits and a three-parameter one is always assumed.  The 8- and
// 16-bit entries are separate from the wider ones, and the c_* types are always
// assumed because their width is the target's (§13.2).
//
// A line marked BLOCKED is the canonical text of an entry the front end cannot
// parse yet: spec/grammar.md §2.9 makes a law's proposition an expression
// (prop_expr = expr), while rules.md B.1 defines the curried implication
// "(P) -> Q" as a type, so no spelling of it reaches the parser.  The text is
// kept, commented, so that enabling it is a change of one flag in
// tools/laws.tab plus the front-end fix.  An implementation lines only the laws
// its protocol has, so a blocked protocol law blocks its lines too.

EOF

awk -F'\t' '
function closeblock() {
    if (open) { print (blocked_open ? "// }" : "}"); open = 0; prev = "}" }
}
function blocked(ind, text) {
    sub(/^ +/, "", text);
    printf "%s// BLOCKED: %s\n", ind, text;
}
function law(ind, text, flags) {
    if (flags == "blocked" || blocked_open) blocked(ind, text);
    else printf "%s%s\n", ind, text;
}
BEGIN { prev = ""; started = 0; blocked_open = 0; seen_blocked = 0 }
$1 == "" { next }
/^#/ {
    closeblock();
    if (!started && substr($0, 1, 6) == "# ----") started = 1;
    if (!started) next;
    if (prev == "law" || prev == "}") print "";
    print "//" substr($0, 2);
    prev = "comment";
    next
}
$1 == "reqdecl" || $1 == "satdecl" {
    closeblock();
    if (prev == "law" || prev == "}") print "";
    w = ($5 == "-") ? "" : " " $5;
    blocked_open = ($7 == "blocked");
    if (blocked_open && !seen_blocked) {
        seen_blocked = 1;
        print "// BLOCKED(M2-satgen): an implementation'"'"'s own compile-time parameters are not in";
        print "// scope for its argument list today (E200: HirDef.as.sat.gen, .ops and .laws";
        print "// are never built, which is M2g'"'"'s HIR payloads).  The canonical text of each";
        print "// generic implementation follows, commented, and unblocking is the removal of the";
        print "// blocked flag in tools/laws.tab once M2g lands.";
        print "//";
    }
    if ($1 == "reqdecl") printf "%spub protocol %s%s {\n", (blocked_open ? "// " : ""), $4, w;
    else printf "%simplement %s%s {\n", (blocked_open ? "// " : ""), $4, w;
    started = 1; open = 1; prev = "open";
    next
}
$1 == "reqlaw" {
    law("    ", sprintf("theorem %s(%s) -> %s;", $3, $4, $5), $7);
    prev = "law"; next
}
$1 == "satlaw" {
    law("    ", sprintf("theorem %s by %s;", $3, $6), $7);
    prev = "law"; next
}
$1 == "freelaw" {
    law("", sprintf("theorem %s(%s) -> %s by %s;", $3, $4, $5, $6), $7);
    prev = "law"; next
}
END { closeblock() }
' "$tab"



