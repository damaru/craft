// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-intel-builtin-decl.c
// tags: sema x86
// review: ok
// c-note: upstream expects errors for calling the Intel intrinsics without a
// declaration in f (undeclared library functions), then declares them and
// calls them correctly in g. SafeC has no implicit declarations and no
// intrinsics, so as an ok_ file f's calls are dropped (they could only be
// the undeclared shape) and only the declared shape from g is kept: each
// intrinsic becomes a plain stub fn with the declared C signature (void*
// becomes i32, since a ptr parameter does not lower). main is added (the
// C test has none) and calls g.
fn _mm_getcsr() -> c_uint {
    var z: c_uint = 0;
    return z;
}

fn _mm_setcsr(a: c_uint) -> void {
    var keep: c_uint = a;
    keep = a;
    return;
}

fn _mm_sfence() -> void {
    return;
}

fn _mm_clflush(p: i32) -> void {
    var keep: i32 = p;
    keep = p;
    return;
}

fn _mm_lfence() -> void {
    return;
}

fn _mm_mfence() -> void {
    return;
}

fn _mm_pause() -> void {
    return;
}

fn f() -> void {
    return;
}

fn g() -> void {
    var v: c_uint = _mm_getcsr();
    _mm_setcsr(v);
    _mm_sfence();
    var zero: i32 = 0;
    _mm_clflush(zero);
    _mm_lfence();
    _mm_mfence();
    _mm_pause();
    return;
}

fn main() -> i32 {
    f();
    g();
    return 0;
}
