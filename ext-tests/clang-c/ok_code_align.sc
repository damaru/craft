// source: refs/rust/src/llvm-project/clang/test/Sema/code_align.c
// tags: sema
// review: ok
// c-note: upstream is a 202-line -verify matrix for [[clang::code_align(N)]]
// on for/while/do only: valid powers of two 4/8/32/64/1024 incl. repeats and
// same-value duplicates accepted; errors for 0, -4, 7, 5000, huge literal,
// non-constant/non-integer args, conflicting repeats, use on assignment/
// declaration, and (C++-only) templates. SafeC has no attributes, so the
// rule the file exercises is folded to a validator fn code_align_ok(n) -> i32
// returning 1 iff n is a power of two in [1, 4096] (the upstream predicate),
// plus duplicate-conflict folded as: equal repeats ok, differing repeats bad
// (checked by caller comparing successive args). Dimension: upstream args
// {8,4,12,0,-4,64.0,none,"abc",32,64,64+64,8+64(conflict),4+4+8,4+4+8+64,
// 7,5000,2^63,int128-shift,neg,A-param,foo2+1,bars+1} fold to the integer
// subset {8,4,0,-4,32,64,1024,7,5000} asserted below; non-integer/none/
// non-constant/decl-position/template cases have no SafeC form and drop.
// foo() body shape kept (two [10]i32 arrays zeroed in a for loop, i=7
// assignment retained as plain stmt); foo1(A) param kept, its loops become
// calls to a bar stub counted in a global-less way (bar returns void; loop
// trip counts 128 kept, reduced loop bodies to bar(I) only as upstream).
// check_code_align_expression folds to a[10] zero loop with a const bars=1
// validator call. C++ templates/main at file end dropped (RUN has C++ form
// only for them; C form has no main). main added (C form has none).
fn bar(x: i32) -> void {
}

fn code_align_ok(n: i32) -> i32 {
    if (n < 1) { return 0; }
    if (n > 4096) { return 0; }
    var m: i32 = n;
    var pow2: i32 = 1;
    while (m > 1) {
        if (m % 2 != 0) { pow2 = 0; }
        m = m / 2;
    }
    if (n == 1) { pow2 = 1; }
    return pow2;
}

fn foo() -> i32 {
    var s: i32 = 0;
    var a: [10]i32 = [0, ..];
    var b: [10]i32 = [0, ..];
    var i: i32 = 0;
    for (i = 0; i < 10; i += 1) {
        a[i] = 0;
        b[i] = a[i];
        s += b[i];
    }
    i = 7;
    s += i;
    var n: [10]i32 = [0, ..];
    s += n[0];
    return s;
}

fn foo1(av: i32) -> i32 {
    var s: i32 = 0;
    for (var ii: i32 = 0; ii < 128; ii += 1) { bar(ii); }
    if (code_align_ok(32) != 1) { s += 1; }
    if (code_align_ok(av) != 0) { s += 1; }
    return s;
}

fn check_code_align_expression() -> i32 {
    var a: [10]i32 = [0, ..];
    var s: i32 = 0;
    for (var i: i32 = 0; i != 10; i += 1) {
        a[i] = 0;
        s += a[i];
    }
    if (code_align_ok(1) != 1) { s += 1; }
    return s;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (code_align_ok(8) != 1) { bad += 1; }
    if (code_align_ok(4) != 1) { bad += 1; }
    if (code_align_ok(0) != 0) { bad += 1; }
    if (code_align_ok(-4) != 0) { bad += 1; }
    if (code_align_ok(32) != 1) { bad += 1; }
    if (code_align_ok(64) != 1) { bad += 1; }
    if (code_align_ok(1024) != 1) { bad += 1; }
    if (code_align_ok(7) != 0) { bad += 1; }
    if (code_align_ok(5000) != 0) { bad += 1; }
    if (code_align_ok(12) != 0) { bad += 1; }
    if (foo() != 7) { bad += 1; }
    if (foo1(0) != 0) { bad += 1; }
    if (check_code_align_expression() != 0) { bad += 1; }
    return bad;
}
