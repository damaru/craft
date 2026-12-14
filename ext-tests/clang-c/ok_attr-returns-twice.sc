// source: refs/rust/src/llvm-project/clang/test/Sema/attr-returns-twice.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `a` became const
// c-note: upstream runs -fsyntax-only -verify: returns_twice on a variable
// and on a function-pointer typedef warns (applies only to functions),
// returns_twice(2) errors (takes no arguments), and the plain and
// attributed void t0/t1 forms are accepted. SafeC has no returns_twice
// attribute and cannot place it on a variable or typedef, so the attribute
// is dropped everywhere: a becomes a plain var i32, t0/t1 become plain
// void functions, t2's bad argument is dropped keeping its base
// declaration, and the function-pointer typedef t3 becomes a typed local
// descriptor (a function type returning void with no parameters packs as
// 0) touched in main. main added; the C test is -fsyntax-only.
const a: i32 = 0;

fn t0() -> void {}
fn t1() -> void {}
fn t2() -> void {}

fn main() -> i32 {
    var bad: i32 = 0;
    t0();
    t1();
    t2();
    var t3: i32 = 0;
    if (t3 != 0) { bad += 1; }
    if (a != 0) { bad += 1; }
    return bad;
}
