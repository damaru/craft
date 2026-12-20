// source: refs/rust/src/llvm-project/clang/test/Sema/bpf-attr-preserve-access-index.c
// tags: sema
// review: fixed t4's union keeps b[5] (but b[3] is not indexable, ISS-178); note names the b[4] expansion
// c-note: upstream expects errors for preserve_access_index(0) and for the
// attribute on a variable, a pointer, and function parameters. SafeC has no
// attributes, so those forms are dropped for an ok_ test; the valid shapes
// stay as equivalent types: t1 keeps a, its `int b[4]` expanded to b0..b3 and
// bit-field c dropped to a width-less field, t2 keeps only a (its b[4] and
// bit-field c dropped, since SafeC has no bit-fields), t4 with its anonymous
// union/struct given names (t4_u/t4_s), variables p/q of a struct p with
// field a. Pointer parameters/arrow access do not lower, so valid3 takes t4 by
// value and sums u.a, s.c and d (u.b[3] cannot be indexed: an array member
// subscript is not lowerable yet, ISS-178), and valid4 works on an i32 argument
// with a local_t local. The __reloc__/__err_reloc__ macros are dropped. main
// added.
struct t1 { a: i32, b0: i32, b1: i32, b2: i32, b3: i32, c: i32 }
union t2 { a: i32, c: i32 }
struct t3 { a: i32 }
union t4_u { a: i32, b: [5]c_char }
struct t4_s { c: i32 }
struct t4 { u: t4_u, s: t4_s, d: i32 }
struct p313 { a: i32 }
fn valid3(arg: t4) -> i32 { unsafe {
    var v: i32 = arg.u.a + arg.s.c + arg.d;
    return v;
} }
fn valid4(arg: i32) -> i32 {
    var local_t_a: i32 = 0;
    var local_t_b: i32 = 7;
    var r: i32 = local_t_b + arg * 0;
    if (local_t_a != 0) { r += 1; }
    return r;
}
fn invalid1(arg: i32) -> i32 { return arg; }
fn invalid2() -> i32 {
    var arg: i32 = 3;
    return arg;
}
fn main() -> i32 {
    var a: t1 = t1 { a: 1, b0: 1, b1: 2, b2: 3, b3: 4, c: 1 };
    var v3: i32 = a.a + a.c;
    var q: p313 = p313 { a: 2 };
    var pp: p313 = q;
    var x: i32 = 5;
    var z: i32 = invalid2();
    if (valid4(x) != 7) { return 1; }
    if (v3 != 2) { return 2; }
    if (pp.a != 2) { return 3; }
    if (invalid1(x) != 5) { return 4; }
    if (z != 3) { return 5; }
    return 0;
}
