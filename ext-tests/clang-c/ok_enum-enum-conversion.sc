// source: refs/rust/src/llvm-project/clang/test/Sema/enum-enum-conversion.c
// tags: sema
// review: ok
// c-note: expected-warning upstream (4x: implicit conversion between
// distinct enumeration types, f1..f4). SafeC enums are nominal and
// converting between them is E300, so each function reads the argument's
// integer value and returns the matching enumerator of its result type
// (all singletons here, so the value is always 0); the discriminants
// -1/-2 are implicit: explicit discriminants are dropped by the emitter and
// a negative discriminant makes even `as i32` E314. main is added for run
// mode; the C test has none.
enum SE1 { N1 }
enum SE2 { N2 }
enum UE1 { P1 }
enum UE2 { P2 }

fn f1(e: UE1) -> UE2 {
    var n: i32 = e as i32;
    if (n == 0) { return UE2.P2; }
    return UE2.P2;
}

fn f2(e: UE1) -> SE1 {
    var n: i32 = e as i32;
    if (n == 0) { return SE1.N1; }
    return SE1.N1;
}

fn f3(e: SE1) -> UE1 {
    var n: i32 = e as i32;
    if (n == 0) { return UE1.P1; }
    return UE1.P1;
}

fn f4(e: SE1) -> SE2 {
    var n: i32 = e as i32;
    if (n == 0) { return SE2.N2; }
    return SE2.N2;
}

fn main() -> i32 {
    var a: UE2 = f1(UE1.P1);
    var b: SE1 = f2(UE1.P1);
    var c: UE1 = f3(SE1.N1);
    var d: SE2 = f4(SE1.N1);
    if (a as i32 != 0) { return 1; }
    if (b as i32 != 0) { return 2; }
    if (c as i32 != 0) { return 3; }
    if (d as i32 != 0) { return 4; }
    return 0;
}
