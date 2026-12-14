// source: refs/rust/src/llvm-project/clang/test/Sema/int-arith-convert.c
// tags: sema
// review: fixed the four global writes are in statement-form unsafe (ISS-173 var globals)
// c-note: expected-no-diagnostics upstream. The C test redeclares each variable
// with __typeof__ of an arithmetic expression to check the usual arithmetic
// conversions (1u+1l is unsigned long, 1+1u and 1u+1 are unsigned, 1ll+1u is
// long long). SafeC has no __typeof__ and no implicit conversions: each
// variable keeps the type of the C expression's result and the operands are
// cast to that common type before adding, which is exactly what the usual
// arithmetic conversions do.
var x: c_ulong = 0;
var y: c_uint = 0;
var z: c_longlong = 0;

fn main() -> i32 {
    var one_i: i32 = 1;
    var one_u: c_uint = 1;
    var one_l: c_long = 1;
    var one_ll: c_longlong = 1;
    unsafe { x = one_u as c_ulong + one_l as c_ulong; }
    unsafe { y = one_i as c_uint + one_u; }
    unsafe { y = one_u + one_i as c_uint; }
    unsafe { z = one_ll + one_u as c_longlong; }
    return 0;
}
