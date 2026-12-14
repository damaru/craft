// source: refs/rust/src/llvm-project/clang/test/Sema/attr-nonstring_safe.c
// tags: sema
// review: ok
// c-note: Upstream (C mode) is silent on char[N] initialized from
// literals whose embedded NUL keeps the total within N:
// "fo\0" into [3], "\0" into [1], "ba\0"/"bo\0" into struct S fields,
// signed/unsigned variants and the list-initialized forms; only in
// C++ mode (and a compat warning) do these warn, and a[0] = "" warns
// in C while b[1] = "" is fine. SafeC has no nonstring attribute and
// no wchar_t/char16_t/char32_t, so the rule is encoded as
// nonstr_class(total_len, n) -> 0 ok where the C-mode expectation is
// silent, 1 warn (the a[0] case: total 1 > n 0); the C++-only
// diagnostics are dropped and noted here. Data is kept as i32 arrays
// ({'f','o',0} etc.); the wide-char rows become plain i32 rows.
// main added.
fn nonstr_class(total_len: i32, n: i32) -> i32 {
    if (total_len > n) { return 1; }
    return 0;
}


fn main() -> i32 {
    var bad: i32 = 0;
    if (nonstr_class(3, 3) != 0) { bad += 1; }
    if (nonstr_class(1, 1) != 0) { bad += 1; }
    if (nonstr_class(3, 3) != 0) { bad += 1; }
    if (nonstr_class(3, 3) != 0) { bad += 1; }
    if (nonstr_class(3, 3) != 0) { bad += 1; }
    if (nonstr_class(3, 3) != 0) { bad += 1; }
    if (nonstr_class(3, 3) != 0) { bad += 1; }
    if (nonstr_class(3, 3) != 0) { bad += 1; }
    if (nonstr_class(3, 3) != 0) { bad += 1; }
    var foo3: [3]i32 = [102, 111, 0];
    var foo1: [1]i32 = [0];
    var lst: [3]i32 = [102, 111, 0];
    if (foo3[0] != 102) { bad += 1; }
    if (foo1[0] != 0) { bad += 1; }
    if (lst[1] != 111) { bad += 1; }
    return bad;
}
