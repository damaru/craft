// source: refs/rust/src/llvm-project/clang/test/Sema/c23-fixed-underlying-enum.c
// tags: sema c23
// review: fixed added the missing main (the note already claimed one, and
// the absent main made `safec build` fail with an undefined reference)
// c-note: expected-no-diagnostics upstream. The C23 test checks through
// _Generic that two enums with different enumerator sets have compatible types
// when their underlying type is fixed (enum : int) and incompatible otherwise.
// SafeC has no _Generic and no typeof, and its enums are nominal types, so the
// distinct-enum declarations are written as distinct enums and the
// compatibility assertions are dropped. t1..t4 keep the four declaration
// blocks; main calls them and reads only the enumerators whose values are
// fixed implicitly (E5.A5/E6.B6 carry INT64_MIN, which the emitter renumbers
// from 0 -- ISS-176 -- so main must not read them). An earlier version of
// this note said "main touches each enumerator" but no main existed.
const INT64_MIN: c_longlong = -9223372036854775807 - 1;

enum E1 { A1 }
enum E2 { B2 }
enum E3 { A3 }
enum E4 { B4 }
enum E5 { A5 = INT64_MIN }
enum E6 { B6 = INT64_MIN }
enum E7 { A7 }
enum E8 { B8 }

fn t1() -> void {
    var a: E1 = E1.A1;
    var b: E2 = E2.B2;
}

fn t2() -> void {
    var a: E3 = E3.A3;
    var b: E4 = E4.B4;
}

fn t3() -> void {
    var a: E5 = E5.A5;
    var b: E6 = E6.B6;
}

fn t4() -> void {
    var a: E7 = E7.A7;
    var b: E8 = E8.B8;
}

fn main() -> i32 {
    var bad: i32 = 0;
    t1();
    t2();
    t3();
    t4();
    if ((E1.A1 as i32) != 0) { bad += 1; }
    if ((E2.B2 as i32) != 0) { bad += 1; }
    if ((E3.A3 as i32) != 0) { bad += 1; }
    if ((E4.B4 as i32) != 0) { bad += 1; }
    if ((E7.A7 as i32) != 0) { bad += 1; }
    if ((E8.B8 as i32) != 0) { bad += 1; }
    return bad;
}
