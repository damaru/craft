// source: refs/rust/src/llvm-project/clang/test/Sema/c23-switch.c
// tags: sema c23
// review: ok
// c-note: upstream is -verify with -Wswitch: three functions switch over an
// auto/__auto_type variable holding E0 and expect the "enumeration value
// 'E0' not handled" warning. SafeC has no `auto`/`__auto_type` deduction
// and no enum underlying-type (`enum : long`); the enum E becomes a plain
// enum with i32 values, and each deduced `v` is an explicit E-typed (as
// i32-backed) local. `bool` locals/params do not lower, so test3's _Bool b
// is an i32 0/1 predicate. The C `switch (v) { }` (empty, warning) becomes
// a SafeC `match` over v with an explicit E0 arm (the well-formed shape
// that silences the warning), keeping the if/assign shape in test3. The
// warning itself has no SafeC diagnostic to mirror and is dropped. main is
// added (C test has none) and drives all three with E0.
enum E { E0 }

fn test1(e: i32) -> i32 {
    var v: i32 = E.E0 as i32;
    var r: i32 = 0;
    match (v) {
        0 => { r = 1; }
        default => { r = 2; }
    }
    return r + e;
}

fn test2(e: i32) -> i32 {
    var v: i32 = E.E0 as i32;
    var r: i32 = 0;
    match (v) {
        0 => { r = 1; }
        default => { r = 2; }
    }
    return r + e;
}

fn test3(b: i32, e: i32) -> i32 {
    var v: i32 = E.E0 as i32;
    if (b == 1) {
        v = e;
    }
    var r: i32 = 0;
    match (v) {
        0 => { r = 1; }
        default => { r = 2; }
    }
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(0) != 1) { bad += 1; }
    if (test2(0) != 1) { bad += 1; }
    if (test3(0, 0) != 1) { bad += 1; }
    if (test3(1, 7) != 2) { bad += 1; }
    return bad;
}
