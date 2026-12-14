// source: refs/rust/src/llvm-project/clang/test/Sema/bitfield.c
// tags: sema c11
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }` (1 of them whole function bodies, where a local initialiser reads the global); var globals `x`, `t5`, `sometest5` kept mutable; earlier review: promoted y is i32 and sometest5 keeps the truncated -1 (3)
// c-note: upstream expects errors for negative/oversize/zero widths, float/double bit-fields, incomplete enum field, anonymous width overflow, sizeof(bit-field), and undeclared function in width; those cases are made well formed while keeping shape. SafeC has no bit-fields: members become plain fields (widths dropped, anonymous fields omitted, field named `var` in C renamed vr because var is reserved), enum-typed/incomplete and float bit-fields become i32/f32 plain fields, __typeof__ promotion checks become explicit-typed locals in main (c_uint for unsigned x:2, i32 promoted), struct Test5/sometest5 init {-1} keeps its truncated value (3) as a named init, and the promoted `int y` of PR3607 becomes an i32 local, typedefs of __typeof__ become explicit i32 locals, test4's sizeof(bit-field) sizeof errors are dropped (plain fields have sizeof) keeping assignment shape via a local, and PR36157 width ternary 1?1:undeclared becomes plain 1. `_ = x` discards are not expressions in SafeC, so sinks are named locals. fn main added (C has none).
enum e0 { e0_v }
struct a { a: i32, b: i32, c: i32, d: i32, e: i32, xx: f32, f: i32, g: i32, h: i32 }
struct b { x: c_uint }
struct Test4 { bitX: c_uint, bitY: c_uint, vr: c_uint }
struct Test5 { n: c_uint }
struct Test6 { pad: i32 }
struct PR36157 { n: i32 }
struct PR8025 { pad: i32 }
fn implicitly_declare_function() -> i32 { return 0; }
var x: b = b { x: 0 };
var x2: b = b { x: 0 };
var t5: Test5 = Test5 { n: 0 };
var sometest5: Test5 = Test5 { n: 3 };
fn test4(t: Test4) -> void {
    var v1: i32 = 0;
    var v2: i32 = 0;
    var t2: Test4 = t;
    t2.bitX = 4;
    v2 = 4;
    if (v1 == 0) { }
    if (v2 == 0) { }
}
fn main() -> i32 {
    unsafe {
        var sa: a = a { a: 0, b: 0, c: 0, d: 0, e: 0, xx: 0.0, f: 0, g: 1, h: 0 };
        x.x = x.x + 1;
        var y: i32 = (x.x as i32) + 1;
        y = (x.x as i32) + 1;
        sometest5.n = 0;
        var s1: i32 = t5.n as i32;
        var s2: i32 = t5.n as i32 + 0;
        t5.n = 0;
        var s3: i32 = t5.n as i32;
        t5.n += 0;
        var s4: i32 = t5.n as i32;
        t5.n = t5.n * 0;
        var s5: i32 = t5.n as i32;
        t5.n += 1;
        var s6: i32 = t5.n as i32;
        t5.n -= 1;
        var s7: c_uint = t5.n;
        t5.n += 1;
        var s8: c_uint = t5.n;
        t5.n -= 1;
        var t4: Test4 = Test4 { bitX: 0, bitY: 0, vr: 0 };
        test4(t4);
        if (y != 2) { return 1; }
        if (sa.g != 1) { return 2; }
        return 0;
    }
}
