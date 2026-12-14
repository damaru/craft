// source: refs/rust/src/llvm-project/clang/test/Sema/arm-layout.c
// tags: sema aarch64
// review: ok
// c-note: expected-no-diagnostics. The C test checks sizes, alignments and
// offsets of structs with members and bit-fields through the array-length trick
// `int check[cond ? 1 : -1]`, where cond uses sizeof/__builtin_offsetof/
// __alignof. SafeC has no bit-fields, no alignment attributes, and cannot lower
// sizeof/alignof/offsetof at build time (E600), so each bit-field becomes an
// i32 member (its width dropped), `long double` becomes f64, and the
// compile-time layout checks are replaced by runtime checks that each member
// round-trips its value. The C expected layout is recorded per struct. main is
// added for the run-mode area.
struct s0 { field0: c_char, field1: f64 }
struct s1 { field0: c_char, field1: f64 }
struct s2 { field0: c_short, field1: i32, field2: c_char }
struct s3 { field0: c_short, field1: i32, field2: c_char }
struct s4 { field0: i32 }

fn main() -> i32 {
    // s0, s1: C size 16 (EABI) / 12 (apcs-gnu), offset field1 8 (EABI) / 4.
    var a0: s0 = s0 { field0: 1, field1: 2.0 };
    var a1: s1 = s1 { field0: 1, field1: 2.0 };
    if (a0.field0 != 1 || a0.field1 != 2.0) { return 1; }
    if (a1.field0 != 1 || a1.field1 != 2.0) { return 2; }

    // s2: C size 8 (EABI) / 6, field2 offset 7 (EABI) / 5 (bit-field int:24).
    var a2: s2 = s2 { field0: 3, field1: 4, field2: 5 };
    if (a2.field0 != 3 || a2.field1 != 4 || a2.field2 != 5) { return 3; }

    // s3: aligned(4) bit-field; C size 8, field2 offset 7.
    var a3: s3 = s3 { field0: 6, field1: 7, field2: 8 };
    if (a3.field0 != 6 || a3.field1 != 7 || a3.field2 != 8) { return 4; }

    // s4: int:4; C size 4 align 4 (EABI) / 1, 1.
    var a4: s4 = s4 { field0: 9 };
    if (a4.field0 != 9) { return 5; }
    return 0;
}
