// source: refs/rust/src/llvm-project/clang/test/Parser/vsx.c
// tags: parser
// review: fixed E401 migration: the 4 var global writes and 4 reads wrapped in the statement form unsafe { ... }
// c-note: upstream is a clang -verify parser test (powerpc64 / powerpc64le,
// +altivec +vsx): `__vector double` and `vector double` are legitimate VSX,
// while `__vector long double` / `vector long double` are expected-errors
// ("cannot use 'long double' with '__vector'"). SafeC has no vector types
// and no long double (f64 is the widest float), so each VSX vector is
// modelled as a [2]f64 lane array (2 doubles = 128 bits, as in ok_altivec)
// and each long-double vector -- which cannot be kept well formed as a
// long-double vector -- becomes a scalar f64 global so an ok_ file stays
// well formed while keeping the shape (declaration only, no element use).
// main is added for the run-mode area (upstream has none); it writes a
// lane of each vector into the `var` globals and reads them back, both
// inside statement-form `unsafe` blocks (ISS-173: reading or writing a
// `var` global requires `unsafe`), and returns 0.
var vv_d1: [2]f64 = [0.0, ..];
var v_d2: [2]f64 = [0.0, ..];
var vv_ld3: f64 = 0.0;
var v_ld4: f64 = 0.0;

fn main() -> i32 {
    unsafe { vv_d1[0] = 1.5; }
    unsafe { v_d2[1] = 2.5; }
    unsafe { vv_ld3 = 3.5; }
    unsafe { v_ld4 = 4.5; }
    var x1: f64 = 0.0;
    var x2: f64 = 0.0;
    var x3: f64 = 0.0;
    var x4: f64 = 0.0;
    unsafe {
        x1 = vv_d1[0];
        x2 = v_d2[1];
        x3 = vv_ld3;
        x4 = v_ld4;
    }
    if (x1 != 1.5) { return 1; }
    if (x2 != 2.5) { return 2; }
    if (x3 != 3.5) { return 3; }
    if (x4 != 4.5) { return 4; }
    return 0;
}
