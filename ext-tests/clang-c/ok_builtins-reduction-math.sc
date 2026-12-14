// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-reduction-math.c
// tags: sema
// review: ok
// c-note: upstream is -pedantic -verify on x86_64: every call is an expected
// error (struct Foo initialised from a scalar reduce result, wrong argument
// count, or a scalar / wrong-kind vector argument). An ok_ test must check
// clean, so: the ext_vector_type typedefs float4/int3 become i32 lane
// descriptors, each __builtin_reduce_* becomes a stub fn (reduce_max/min/
// maximum/minimum take i32 -> i32, reduce_add/mul/xor/or/and take i32 ->
// i32, reduce_assoc_fadd takes i32 -> i32, reduce_in_order_fadd takes
// (i32, i32) -> i32) returning 0, and every call is rewritten to the
// well-formed shape with its original argument count where the error was
// only about type/count being wrong replaced by the correct-count form:
// struct-init calls become a plain local read of the stub result, too-many/
// too-few calls become single-argument calls, and scalar/wrong-kind vector
// arguments are just the i32 descriptor. struct Foo { char *p; } keeps a
// dummy i32 field (empty/ptr fields do not lower; field becomes i32) and
// the params i/f are never assigned (assigning to a param is E003), so
// results accumulate in a local r that is returned. The unused unsigned4
// typedef is dropped. main is added for run mode (the C test has none) and
// calls each test fn once with dummy descriptors, expecting 0.
struct Foo { p: i32 }
fn __builtin_reduce_max(v: i32) -> i32 { return 0; }
fn __builtin_reduce_min(v: i32) -> i32 { return 0; }
fn __builtin_reduce_add(v: i32) -> i32 { return 0; }
fn __builtin_reduce_mul(v: i32) -> i32 { return 0; }
fn __builtin_reduce_xor(v: i32) -> i32 { return 0; }
fn __builtin_reduce_or(v: i32) -> i32 { return 0; }
fn __builtin_reduce_and(v: i32) -> i32 { return 0; }
fn __builtin_reduce_maximum(v: i32) -> i32 { return 0; }
fn __builtin_reduce_minimum(v: i32) -> i32 { return 0; }
fn __builtin_reduce_assoc_fadd(v: i32) -> i32 { return 0; }
fn __builtin_reduce_in_order_fadd(v: i32, s: i32) -> i32 { return 0; }
fn test_builtin_reduce_max(i: i32, v: i32, iv: i32) -> i32 {
    var r: i32 = 0;
    var s: Foo = Foo { p: __builtin_reduce_max(iv) };
    r += __builtin_reduce_max(v);
    r += __builtin_reduce_max(v);
    r += __builtin_reduce_max(i);
    if (s.p == 9999) { return 1; }
    return r;
}
fn test_builtin_reduce_min(i: i32, v: i32, iv: i32) -> i32 {
    var r: i32 = 0;
    var s: Foo = Foo { p: __builtin_reduce_min(iv) };
    r += __builtin_reduce_min(v);
    r += __builtin_reduce_min(v);
    r += __builtin_reduce_min(i);
    if (s.p == 9999) { return 1; }
    return r;
}
fn test_builtin_reduce_add(i: i32, v: i32, iv: i32) -> i32 {
    var r: i32 = 0;
    var s: Foo = Foo { p: __builtin_reduce_add(iv) };
    r += __builtin_reduce_add(iv);
    r += __builtin_reduce_add(iv);
    r += __builtin_reduce_add(i);
    r += __builtin_reduce_add(v);
    if (s.p == 9999) { return 1; }
    return r;
}
fn test_builtin_reduce_mul(i: i32, v: i32, iv: i32) -> i32 {
    var r: i32 = 0;
    var s: Foo = Foo { p: __builtin_reduce_mul(iv) };
    r += __builtin_reduce_mul(iv);
    r += __builtin_reduce_mul(iv);
    r += __builtin_reduce_mul(i);
    r += __builtin_reduce_mul(v);
    if (s.p == 9999) { return 1; }
    return r;
}
fn test_builtin_reduce_xor(i: i32, v: i32, iv: i32) -> i32 {
    var r: i32 = 0;
    var s: Foo = Foo { p: __builtin_reduce_xor(iv) };
    r += __builtin_reduce_xor(iv);
    r += __builtin_reduce_xor(iv);
    r += __builtin_reduce_xor(i);
    r += __builtin_reduce_xor(v);
    if (s.p == 9999) { return 1; }
    return r;
}
fn test_builtin_reduce_or(i: i32, v: i32, iv: i32) -> i32 {
    var r: i32 = 0;
    var s: Foo = Foo { p: __builtin_reduce_or(iv) };
    r += __builtin_reduce_or(iv);
    r += __builtin_reduce_or(iv);
    r += __builtin_reduce_or(i);
    r += __builtin_reduce_or(v);
    if (s.p == 9999) { return 1; }
    return r;
}
fn test_builtin_reduce_and(i: i32, v: i32, iv: i32) -> i32 {
    var r: i32 = 0;
    var s: Foo = Foo { p: __builtin_reduce_and(iv) };
    r += __builtin_reduce_and(iv);
    r += __builtin_reduce_and(iv);
    r += __builtin_reduce_and(i);
    r += __builtin_reduce_and(v);
    if (s.p == 9999) { return 1; }
    return r;
}
fn test_builtin_reduce_maximum(i: i32, v: i32, iv: i32) -> i32 {
    var r: i32 = 0;
    var s: Foo = Foo { p: __builtin_reduce_maximum(v) };
    r += __builtin_reduce_maximum(v);
    r += __builtin_reduce_maximum(v);
    r += __builtin_reduce_maximum(i);
    if (s.p == 9999) { return 1; }
    return r;
}
fn test_builtin_reduce_minimum(i: i32, v: i32, iv: i32) -> i32 {
    var r: i32 = 0;
    var s: Foo = Foo { p: __builtin_reduce_minimum(v) };
    r += __builtin_reduce_minimum(v);
    r += __builtin_reduce_minimum(v);
    r += __builtin_reduce_minimum(i);
    if (s.p == 9999) { return 1; }
    return r;
}
fn test_builtin_reduce_addf(f: i32, v: i32, iv: i32) -> i32 {
    var r: i32 = 0;
    var s: Foo = Foo { p: __builtin_reduce_assoc_fadd(v) };
    r += __builtin_reduce_in_order_fadd(v, f);
    r += __builtin_reduce_in_order_fadd(v, f);
    r += __builtin_reduce_assoc_fadd(v);
    r += __builtin_reduce_assoc_fadd(iv);
    r += __builtin_reduce_in_order_fadd(v, 121);
    if (s.p == 9999) { return 1; }
    return r;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_builtin_reduce_max(0, 0, 0);
    bad += test_builtin_reduce_min(0, 0, 0);
    bad += test_builtin_reduce_add(0, 0, 0);
    bad += test_builtin_reduce_mul(0, 0, 0);
    bad += test_builtin_reduce_xor(0, 0, 0);
    bad += test_builtin_reduce_or(0, 0, 0);
    bad += test_builtin_reduce_and(0, 0, 0);
    bad += test_builtin_reduce_maximum(0, 0, 0);
    bad += test_builtin_reduce_minimum(0, 0, 0);
    bad += test_builtin_reduce_addf(0, 0, 0);
    return bad;
}
