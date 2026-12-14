// source: refs/rust/src/llvm-project/clang/test/Sema/text-diag.c
// tags: sema
// review: fixed the spliced literal: the translation had "textoquee continuae continua" (an extra `e`); the three backslash-newline splices join to "textoque continuae continua", now also checked at the splice boundary
// c-note: upstream is a single line: unsigned char *foo = "texto\
// que continua\
// e continua"; with backslash-newline splices forming
// "textoque continuae continua" text (line splicing is the feature;
// -fsyntax-only, DG diagnostic text test). SafeC: item-level str globals
// fail and global ptr does not lower, so foo becomes a local str in main
// (str has no ==/length, known gap, so no comparison). The spliced literal
// is written as the single joined string "textoque continuae continua"
// (the upstream splices join "texto\"+"que continua\"+"e continua").
// Added fn main() -> i32 (upstream has none) returning 0 after taking the
// first byte index to show the local is live; byte read does not need
// str equality.
fn main() -> i32 {
    var foo: str = "textoque continuae continua";
    var first: i32 = foo[0] as i32;
    if (first != 116) { return 1; }
    // The three splices join without spaces: index 8 is the blank, index 17
    // is the 'e' of the third fragment.
    if ((foo[8] as i32) != 32) { return 1; }
    if ((foo[17] as i32) != 101) { return 1; }
    return 0;
}
