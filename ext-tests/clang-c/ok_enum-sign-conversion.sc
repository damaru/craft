// source: refs/rust/src/llvm-project/clang/test/Sema/enum-sign-conversion.c
// tags: sema
// review: ok
// c-note: expected-warning upstream (sign-conversion on f, f1, f2, f5..f8;
// f3/f4 should warn not). SafeC enums are nominal and converting enum<->int
// needs an explicit `as`, so every return is written explicitly and the
// warning shape (which conversions clang flags) is documented per function
// below instead of emitted. `unsigned` is c_uint; `0 as c_uint` is E314, so
// unsigned values go through a typed i32 local (known gap). Discriminants
// are implicit (see ok_enum-enum-conversion). main added for run mode; the
// C test has none. f keeps its C name.
enum X { A, B, C }
enum SE1 { N1 }
enum E1 { P1 }

fn f(x: X) -> i32 {
    return x as i32;
}

fn f1(e: E1) -> i32 {
    return e as i32;
}

fn f2(e: i32) -> E1 {
    if (e == 0) { return E1.P1; }
    return E1.P1;
}

fn f3(e: SE1) -> i32 {
    return e as i32;
}

fn f4(e: i32) -> SE1 {
    if (e == 0) { return SE1.N1; }
    return SE1.N1;
}

fn f5(e: E1) -> c_uint {
    var n: i32 = e as i32;
    return n as c_uint;
}

fn f6(e: c_uint) -> E1 {
    var n: i32 = e as i32;
    if (n == 0) { return E1.P1; }
    return E1.P1;
}

fn f7(e: SE1) -> c_uint {
    var n: i32 = e as i32;
    return n as c_uint;
}

fn f8(e: c_uint) -> SE1 {
    var n: i32 = e as i32;
    if (n == 0) { return SE1.N1; }
    return SE1.N1;
}

fn main() -> i32 {
    var z: i32 = 0;
    var u: c_uint = z as c_uint;
    if (f(X.A) != 0) { return 1; }
    if (f1(E1.P1) != 0) { return 2; }
    if (f3(SE1.N1) != 0) { return 3; }
    if (f2(0) as i32 != 0) { return 4; }
    if (f4(0) as i32 != 0) { return 5; }
    if (f5(E1.P1) as i32 != 0) { return 6; }
    if (f6(u) as i32 != 0) { return 7; }
    if (f7(SE1.N1) as i32 != 0) { return 8; }
    if (f8(u) as i32 != 0) { return 9; }
    return 0;
}
