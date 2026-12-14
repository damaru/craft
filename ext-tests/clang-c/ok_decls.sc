// source: refs/rust/src/llvm-project/clang/test/Parser/decls.c
// tags: parser
// review: fixed E401 migration: read-only global `v` became const
// c-note: upstream (-verify) parses file-scope `int v;` and decls inside a
// compound statement (a, block-scoped b, GNU statement-expression z with
// inner w), then expects errors for a declaration where a statement is
// required (`if (1) int x;`, `for (;;) int c;`), a warning for label-
// followed-by-declaration y, and undeclared-identifier errors when b/w/
// x/c are used outside their scopes. SafeC requires blocks around decls,
// has no GNU statement expressions and no labels, so: the statement-
// expression becomes a plain block computing z = w (12); the if/for-
// without-braces decl errors become braced blocks declaring x/c (well
// formed, dropped diagnostics); label y becomes a plain decl after a
// no-op (label dropped); the out-of-scope uses (void)b/w/x/c are dropped
// (they are the expected errors). All values kept are observable: v is a
// file global set to 7, a/z/y are locals main returns 0 only if they hold
// a=1, z=12, y=2. Main added for run mode (C test has no main; its func
// body becomes main).
const v: i32 = 7;

fn main() -> i32 {
    var a: i32 = 1;
    {
        var b: i32 = 2;
        if (b != 2) { return 1; }
    }
    var z: i32 = 0;
    {
        var w: i32 = 12;
        z = w;
    }
    if (1 == 1) {
        var x: i32 = 3;
        if (x != 3) { return 2; }
    }
    var cnt: i32 = 0;
    while (cnt < 1) {
        var c: i32 = 4;
        if (c != 4) { return 3; }
        cnt += 1;
    }
    var y: i32 = 2;
    if (a != 1) { return 4; }
    if (z != 12) { return 5; }
    if (y != 2) { return 6; }
    if (v != 7) { return 7; }
    return 0;
}
