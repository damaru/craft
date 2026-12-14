// source: refs/rust/src/llvm-project/clang/test/Parser/pointer_promotion.c
// tags: parser
// review: fixed the mangled c-note is rewritten to say what the translation does
// c-note: upstream is -verify: six comparisons of distinct pointer types /
// pointer-vs-integer each draw an expected warning (`ip < cp`, `cp < fp`,
// `fp < bp`, `ip == cp`, `ip < 7`, `sint < ip`). SafeC local/global ptr and
// distinct-pointer comparisons on handles do not lower, so vp/ip/cp/fp/bp
// are i32 address handles (the void/int/char/struct foo/struct bar pointee
// kinds kept only as distinct starting values 0/10/20/30/40) and `sint` is a
// c_short; every comparison is kept in integer form with the same operands
// and operators, and the empty bodies stay empty. `void *vp` is unused
// upstream too, so here it is only declared. `test` is a reserved word in
// SafeC (E114), so the function is `test_fn`. fn main added (C has none):
// for these handle values the three pointer `<` comparisons and
// `sint < ip` hold, `ip < 7` (10 < 7) and `ip == cp` do not, so n == 4.
fn test_fn() -> i32 {
    var vp: i32 = 0;
    var ip: i32 = 10;
    var cp: i32 = 20;
    var fp: i32 = 30;
    var bp: i32 = 40;
    var sint: c_short = 7;
    var n: i32 = 0;
    if (ip < cp) { n += 1; }
    if (cp < fp) { n += 1; }
    if (fp < bp) { n += 1; }
    if (ip < 7) { n += 1; }
    if ((sint as i32) < ip) { n += 1; }
    if (ip == cp) { n += 1; }
    return n;
}

fn main() -> i32 {
    if (test_fn() != 4) { return 1; }
    return 0;
}
