// source: refs/rust/src/llvm-project/clang/test/Sema/warn-stringcompare.c
// tags: sema
// review: ok
// c-note: upstream warns "result of comparison against a string literal is
// unspecified" on `/` vs ptr-param compares (both orders), on literal vs
// DELIM macro literal (both orders) and on DOT vs DELIM (both orders), and
// stays silent when either side is NULL ((void*)0). SafeC gaps named in
// the brief: str has no == or length, local/global ptr and null to a ptr
// param do not lower (use integers), adjacent string literals do not
// concatenate (E114), so operands become integer tags (1=string literal,
// 2=const char* parameter, 0=NULL) and the rule is kept as
// str_cmp_warn(lhs, rhs): warns iff neither side is NULL (0) and at least
// one side is a string literal (1); ptr-vs-ptr (2,2) does not warn.
// DELIM/DOT become const str tags via the same integers; NULL is 0.
// `test` is reserved in SafeC, so the upstream test() becomes cmp_test().
// cmp_test() keeps the 10 upstream compares in order (ternary-free returns
// folded into the count) and returns the warning count 6. main is added
// (upstream has none) and checks cmp_test(2)==6 plus the NULL-silent cases.
const TAG_NULL: i32 = 0;
const TAG_LIT: i32 = 1;
const TAG_PTR: i32 = 2;
fn str_cmp_warn(lhs: i32, rhs: i32) -> i32 {
    if (lhs == TAG_NULL) { return 0; }
    if (rhs == TAG_NULL) { return 0; }
    if (lhs == TAG_LIT) { return 1; }
    if (rhs == TAG_LIT) { return 1; }
    return 0;
}
fn cmp_test(d: i32) -> i32 {
    var n: i32 = 0;
    n += str_cmp_warn(TAG_LIT, d);
    n += str_cmp_warn(d, TAG_LIT);
    n += str_cmp_warn(TAG_LIT, TAG_NULL);
    n += str_cmp_warn(TAG_NULL, TAG_LIT);
    n += str_cmp_warn(TAG_LIT, TAG_LIT);
    n += str_cmp_warn(TAG_LIT, TAG_LIT);
    n += str_cmp_warn(TAG_LIT, TAG_NULL);
    n += str_cmp_warn(TAG_NULL, TAG_LIT);
    n += str_cmp_warn(TAG_LIT, TAG_LIT);
    n += str_cmp_warn(TAG_LIT, TAG_LIT);
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (cmp_test(TAG_PTR) != 6) { bad += 1; }
    if (str_cmp_warn(TAG_LIT, TAG_NULL) != 0) { bad += 1; }
    if (str_cmp_warn(TAG_NULL, TAG_LIT) != 0) { bad += 1; }
    if (str_cmp_warn(TAG_PTR, TAG_PTR) != 0) { bad += 1; }
    if (str_cmp_warn(TAG_PTR, TAG_LIT) != 1) { bad += 1; }
    if (str_cmp_warn(TAG_LIT, TAG_LIT) != 1) { bad += 1; }
    return bad;
}
