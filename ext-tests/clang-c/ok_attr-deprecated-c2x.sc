// source: refs/rust/src/llvm-project/clang/test/Sema/attr-deprecated-c2x.c
// tags: sema c23
// review: fixed E401 migration: 3 read-only globals `var_v`, `test2`, `test3` became const; 2 accesses wrapped in the statement form `unsafe { ... }`; var global `i_v` kept mutable; earlier review: restored the C globals test2/test3 that had become invented fns
// c-note: upstream expects deprecation warnings for [[deprecated]] on f/g/
// var/old_fn/struct field x/typedef foo_dep/struct bar_dep/i (with message),
// an unknown-attribute warning for invalid_attribute, and an error for a
// two-argument [[deprecated]]. An ok_ test must check clean: SafeC has no
// [[deprecated]] attribute, so every item is a plain declaration - f/g/
// old_fn plain fns (g's later plain redeclaration collapses), var/i plain
// vars, struct foo keeps field x, foo_dep is a type alias, bar_dep a plain
// struct; test2/test3 keep their C role as pointer globals (i32
// descriptors, since ptr globals/params do not lower); test5, whose only
// content is the erroneous two-arg attribute, becomes a plain fn with a
// body. Uses (f(), var, F->x, designated init) become ordinary
// field reads/writes on values. main is added for run mode; the C test
// has none.
struct foo { x: i32 }
struct bar_dep { x: i32 }

type foo_dep = foo;

const var_v: i32 = 3;
var i_v: i32 = 12;
const test2: i32 = 0;
const test3: i32 = 0;

fn f() -> i32 { return 1; }
fn g() -> i32 { return 2; }
fn old_fn() -> i32 { return old_fn() + 1; }

fn test5() -> i32 { return 0; }

fn a() -> i32 {
    var via_f: i32 = f();
    var via_g: i32 = g();
    return via_f + via_g + var_v;
}

fn test1(f_arg: foo) -> foo {
    var fld: foo = f_arg;
    fld.x += 1;
    var f1: foo = foo { x: 17 };
    var f2: foo = foo { x: 17 };
    fld.x = f1.x + f2.x;
    return fld;
}

fn test4() -> i32 {
    unsafe { i_v = 12; }
    unsafe { return i_v; }
}

fn w() -> i32 {
    return var_v;
}

fn main() -> i32 {
    var t: foo = test1(foo { x: 0 });
    if (t.x != 34) { return 1; }
    if (a() != 6) { return 2; }
    if (test4() != 12) { return 3; }
    if (w() != 3) { return 4; }
    var dep: foo_dep = foo_dep { x: 9 };
    if (dep.x != 9) { return 5; }
    var bd: bar_dep = bar_dep { x: 8 };
    if (bd.x != 8) { return 6; }
    if (test5() != 0) { return 7; }
    return 0;
}
