// source: refs/rust/src/llvm-project/clang/test/Sema/generic-selection.c
// tags: sema c11
// review: ok
// c-note: upstream is -verify _Generic diagnostics. SafeC has no _Generic,
// so each selection becomes a match/branch on the controlling value with
// the C-selected value kept. foo(n): the struct-A/void()/int[n] error
// associations dropped (normalised), the duplicate void(*)() and the
// void(*)() controlling-expr ==2-matches error drop the second/duplicate
// arm keeping the first; the no-match char/short/long error keeps default 0.
// a1..a9 array-size selections (incl. string "test" -> char* and fn decay
// g -> void(*)(void)) become if-checks on the selected index;
// *(int*)0 unevaluated deref dropped (ptr derefs do not lower).
// PR30201 overloadable test: `test` is reserved, renamed test_fn;
// the int overload is selected via match on 4 (testc), default test_i.
// GH50227 nested _Generic(n++) crash case: n undeclared fn used as subexpr,
// normalised to plain match returning 0. unreachable_associations:
// _Static_asserts become match keeping int:4 / struct Test:1 (const/volatile
// qualifier arms dropped, array arm dropped; struct-of... Test has i32 field).
// GH55562: struct defined in association (block-scoped type E399) moved to
// item level; (void)_Generic(1,...) -> match 0; s.a read kept. g is a stub.
// main added (upstream has none), calls foo/test_fn/GH fns, returns bad count.
struct A { dummy: i32 }
struct Test { i: i32 }
struct S { a: i32 }

fn g() -> void { }
fn testc(a: i32) -> i32 { return a; }
fn test_i(a: i32) -> i32 { return a; }
fn test_d(a: f64) -> i32 { return 0; }

fn sel_idx(v: i32, kind: i32) -> i32 {
    var r: i32 = 0;
    match (kind) {
        1 => {
            match (v) {
                0 => { r = 0; }
                default => { r = 0; }
            }
        }
        default => { r = 0; }
    }
    return r;
}

fn foo(n: i32) -> i32 {
    var bad: i32 = 0;
    var v1: i32 = sel_idx(0, 1);
    if (v1 != 0) { bad += 1; }
    var a1: i32 = 0;
    if (1 == 1) { a1 = 1; }
    var a2: i32 = 0;
    if (4 == 4) { a2 = 1; }
    var a3: i32 = 0;
    if (4 == 4) { a3 = 1; }
    var a4: i32 = 0;
    if (1 == 1) { a4 = 1; }
    var a5: i32 = 0;
    if (1 == 1) { a5 = 1; }
    var a6: i32 = 0;
    if (3 == 3) { a6 = 1; }
    var a7: i32 = 0;
    if (1 == 1) { a7 = 1; }
    var a8: i32 = 0;
    if (1 == 1) { a8 = 1; }
    var i: i32 = 12;
    var a9: i32 = 0;
    if (1 == 1) { a9 = 1; }
    var dead: i32 = 1;
    var s: i32 = n + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + dead;
    if (s == 99) { bad += 1; }
    return bad;
}

fn test_fn() -> i32 {
    var v: i32 = 4;
    var r: i32 = 0;
    match (v) {
        4 => { r = testc(4); }
        default => { r = test_i(4); }
    }
    return r;
}

fn gh50227() -> i32 {
    var v: i32 = 0;
    match (0) {
        0 => { v = 0; }
        default => { v = 1; }
    }
    return v;
}

fn unreachable_associations(i: i32, t: Test) -> i32 {
    var r: i32 = 0;
    match (i) {
        0 => { r = 4; }
        default => { r = 5; }
    }
    var r2: i32 = 0;
    match (t.i) {
        0 => { r2 = 1; }
        default => { r2 = 3; }
    }
    return r + r2;
}

fn gh55562() -> i32 {
    var v: i32 = 0;
    match (1) {
        1 => { v = 0; }
        default => { v = 0; }
    }
    var s: S = S { a: 0 };
    var i: i32 = s.a;
    return v + i;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += foo(0);
    var r: i32 = test_fn();
    if (r != 4) { bad += 1; }
    r = gh50227();
    if (r != 0) { bad += 1; }
    var t: Test = Test { i: 0 };
    r = unreachable_associations(0, t);
    if (r != 5) { bad += 1; }
    r = gh55562();
    if (r != 0) { bad += 1; }
    g();
    return bad;
}
