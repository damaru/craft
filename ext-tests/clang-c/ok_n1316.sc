// source: refs/rust/src/llvm-project/clang/test/C/C11/n1316.c
// tags: conformance c11
// review: ok
// c-note: upstream expects errors (N1316: no implicit pointer<->float
// conversion) at every init / argument / assignment / struct-field
// initialiser x87? mix of float and void *. SafeC has no void * and local/
// global ptr does not lower (use integers), so the pointer side is an i32
// descriptor (0 = null) and the float side stays f32; with distinct types
// the C initialisers would not type-check in SafeC either, so each site is
// made well formed in its valid direction only: descriptors are built by
// to_ptr(desc) and read back by to_float(desc) helpers that just carry the
// i32 value, the struct literal puts the float in flt and the descriptor
// in ptr, and call_ptr/call_float keep their signatures as (i32)/(f32)
// sinks. Block-scoped struct S is moved to item level (block-scoped type
// is E399). The erroneous float<->ptr assignments keep their shape as
// f = to_float(vp) / vp = to_ptr(f). main (calling test) is added.
struct S1316 {
    ptr: i32,
    flt: f32,
}

fn to_ptr_f(v: f32) -> i32 {
    return v as i32;
}

fn to_float_p(v: i32) -> f32 {
    return v as f32;
}

fn call_ptr(v: i32) -> void {
    var sink: i32 = v;
    sink = sink;
}

fn call_float(v: f32) -> void {
    var sink: f32 = v;
    sink = sink;
}

fn ctest(in_f: f32, in_vp: i32) -> void {
    var f: f32 = to_float_p(in_vp);
    var vp: i32 = to_ptr_f(in_f);
    call_ptr(vp);
    call_float(f);
    vp = to_ptr_f(f);
    f = to_float_p(vp);
    var s: S1316 = S1316 { ptr: vp, flt: f };
    var sink: i32 = s.ptr + (s.flt as i32);
    sink = sink;
}

fn main() -> i32 {
    ctest(1.5, 0);
    return 0;
}
