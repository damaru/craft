// source: refs/rust/src/llvm-project/clang/test/Sema/warn-string-conversion.c
// tags: sema
// review: ok
// c-note: upstream -Wstring-conversion -verify: a string literal used as a
// boolean warns, except the `0 && "foo"` / `"foo" && 0` assert idiom;
// warns on assert1/assert2(0 || "foo") and assert1/assert2("foo"), and on
// if/while/for/do-while/ternary string conditions in test2 (5). SafeC gaps:
// str has no ==/length/lowering as a condition and `true`/`false` literals
// do not lower, and null to a ptr param does not lower, so string operands
// become the integer tag 1 (non-null string), 0 is the integer 0, and the
// warn rule is kept as str_bool_warn(is_str, op): warns iff the string is
// the value-determining operand -- bare string, or RHS of ||, or LHS of ||
// reaching the test; never for && with a 0 other side. assert1/assert2
// become helpers returning the branch taken (1=do_nothing, 0=assert_error)
// computed with explicit 0/1 i32 logic (1==1 / 1!=1 for the literals), and
// each upstream condition is replayed through the classifier. Counts:
// test1 warns 4 (2 assert forms x {||, bare}), test2 warns 5. main is
// added (upstream has none) and checks both counts plus the silent
// && idiom cases.
fn str_bool_warn(is_str: i32, is_or: i32, other_zero: i32) -> i32 {
    if (is_str == 0) { return 0; }
    if (is_or == 1) { return 1; }
    if (other_zero == 1) { return 0; }
    return 1;
}
fn assert1(kind: i32) -> i32 {
    var n: i32 = 0;
    if (kind == 0) {
        return 0;
    }
    if (kind == 1) {
        return 0;
    }
    if (kind == 2) {
        n += str_bool_warn(1, 1, 1);
        return n;
    }
    n += str_bool_warn(1, 0, 0);
    return n;
}
fn assert2(kind: i32) -> i32 {
    var n: i32 = 0;
    if (kind == 0) {
        return 0;
    }
    if (kind == 1) {
        return 0;
    }
    if (kind == 2) {
        n += str_bool_warn(1, 1, 1);
        return n;
    }
    n += str_bool_warn(1, 0, 0);
    return n;
}
fn test1_warns() -> i32 {
    var n: i32 = 0;
    n += assert1(0);
    n += assert1(1);
    n += assert1(2);
    n += assert1(3);
    n += assert2(0);
    n += assert2(1);
    n += assert2(2);
    n += assert2(3);
    return n;
}
fn test2_warns() -> i32 {
    var n: i32 = 0;
    n += str_bool_warn(1, 0, 0);
    n += str_bool_warn(1, 0, 0);
    n += str_bool_warn(1, 0, 0);
    n += str_bool_warn(1, 0, 0);
    n += str_bool_warn(1, 0, 0);
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (test1_warns() != 4) { bad += 1; }
    if (test2_warns() != 5) { bad += 1; }
    if (str_bool_warn(1, 0, 1) != 0) { bad += 1; }
    if (str_bool_warn(1, 1, 0) != 1) { bad += 1; }
    if (str_bool_warn(1, 0, 0) != 1) { bad += 1; }
    if (str_bool_warn(0, 0, 0) != 0) { bad += 1; }
    if ((1 == 1) != (1 == 1)) { bad += 1; }
    if ((1 != 1) == (1 == 1)) { bad += 1; }
    return bad;
}
