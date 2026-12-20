// source: refs/rust/src/llvm-project/clang/test/Sema/type-spec-struct-union.c
// tags: sema
// review: ok
// c-note: upstream checks C99 type-specifier struct/union introduction and
// scoping warnings (several expected-warnings, kept well formed here). SafeC
// has no forward type-specifier introduction, no pointer-to-struct fields
// that lower, and block-scoped types are E399, so: the anonymous union in S1
// is a named `union U1` whose `struct S2 *`/`struct S3 *` members become
// `i32` descriptors; `test_struct_scope`/`_2` take and compare those
// descriptors instead of dereferencing `s1->u1.x`; the block-scope
// `struct S4`/parameter `struct S5` declarations become item-level structs
// S4/S5; in S6 the anonymous enum field becomes an `i32` field holding
// `Bar.BAR as i32` (enum-typed fields sit in the i32 subset here);
// `z_foo.baz` (a `struct bar_baz *`) becomes an `i32` descriptor in ZFoo,
// and `wizbiz_quxPoof` returns the mode value (`Mode.HOP`/`Mode.SQUAT`,
// implicit discriminants as in C) instead of writing through two pointers.
// The K&R parameter list becomes ordinary SafeC parameters. Union values
// are built with a single field set because the two members alias. main is
// added for the run-mode area.
union U1 { x: i32, y: i32 }

struct S1 { u1: U1 }
struct S2 { x: i32 }
struct S3 { y: i32 }
struct S4 { y: i32 }
struct S5 { y: i32 }

enum Bar { BAR }

struct S6 { e: i32 }

enum Mode {
    SQUAT, FLAG, DICT4, DICT3, DICT2, DICT1, DICT0,
    HOP, CHECK4, CHECK3, CHECK2, CHECK1, DONE, BAD
}

struct bar_baz { mode: Mode, nowrap: i32 }
struct ZFoo { baz: i32 }

fn test_struct_scope(s1: S1, s2: i32, s3: i32) -> i32 { unsafe {
    if (s1.u1.x == s2) { return 1; }
    if (s1.u1.y == s3) { return 1; }
    return 0;
} }

fn test_struct_scope_2(s1: S1) -> i32 { unsafe {
    var s2: i32 = 0;
    if (s1.u1.x == s2) { return 1; }
    return 0;
} }

fn test_struct_scope_3(s4: i32) -> i32 {
    var s4_2: i32 = 0;
    if (s4 == s4_2) { return 1; }
    return 0;
}

fn f(s5: S5) -> i32 {
    return s5.y;
}

fn test_S6() -> i32 {
    var a: S6 = S6 { e: 0 };
    a.e = Bar.BAR as i32;
    return a.e;
}

fn wizbiz_quxPoof(z: ZFoo, nowrap: i32) -> i32 {
    var baz: i32 = z.baz;
    if (baz == 0) { return Mode.SQUAT as i32; }
    if (nowrap != 0) { return Mode.HOP as i32; }
    return Mode.SQUAT as i32;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var s1: S1 = S1 { u1: U1 { x: 5 } };
    if (test_struct_scope(s1, 5, 9) != 1) { bad += 1; }
    var s1y: S1 = S1 { u1: U1 { y: 6 } };
    if (test_struct_scope(s1y, 9, 6) != 1) { bad += 1; }
    var s1z: S1 = S1 { u1: U1 { x: 0 } };
    if (test_struct_scope_2(s1z) != 1) { bad += 1; }
    if (test_struct_scope_3(0) != 1) { bad += 1; }
    var s5: S5 = S5 { y: 4 };
    if (f(s5) != 4) { bad += 1; }
    if (test_S6() != 0) { bad += 1; }
    var z: ZFoo = ZFoo { baz: 1 };
    if (wizbiz_quxPoof(z, 1) != 7) { bad += 1; }
    if (wizbiz_quxPoof(z, 0) != 0) { bad += 1; }
    var bb: bar_baz = bar_baz { mode: Mode.SQUAT, nowrap: 0 };
    bb.mode = Mode.HOP;
    if ((bb.mode as i32) != 7) { bad += 1; }
    return bad;
}
