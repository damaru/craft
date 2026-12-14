// source: refs/rust/src/llvm-project/clang/test/Sema/attr-used.c
// tags: sema
// review: fixed E401 migration: 3 read-only globals `l0`, `l1`, `a` became const
// c-note: upstream is -verify: 'used' on the non-definition externs
// l0/l1 warns, on struct type s errors (only variables with non-local
// storage, functions and ObjC methods apply), on local b in f1 errors,
// and the repeated static declaration of f0 at the end is accepted.
// SafeC has no __attribute__((used)), so every attribute is dropped,
// l0/l1 become plain definitions, s is a plain struct, b is a plain
// local, and the duplicate f0 declaration keeps only the definition.
// main is added for run mode; the C test has none.
const l0: i32 = 0;
const l1: i32 = 0;

struct s { x: i32 }

const a: i32 = 0;

fn f0() -> void { }

fn f1() -> void {
    var a_local: i32 = 0;
    var b: i32 = 0;
    if (a_local != 0) { }
    if (b != 0) { }
}

fn main() -> i32 {
    var sv: s = s { x: 3 };
    f0();
    f1();
    if (sv.x != 3) { return 1; }
    return l0 + l1 + a;
}
