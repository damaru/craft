// source: refs/rust/src/llvm-project/clang/test/C/C11/n1460.c
// tags: conformance c11
// review: fixed the read of the float global fc_re moved into a statement-form unsafe block (E401; a const f64 item is ISS-184)
// c-note: upstream is expected-no-diagnostics conditional on the target
// supporting _Complex and VLAs: file-scope float/double/long double
// _Complex variables fc/dc/ldc, and func(int n, int m[n]) with a local
// int array[n]. SafeC has no complex types and no VLAs (variable-length
// arrays have no form; a runtime-sized local array cannot be written), so
// each _Complex global becomes a pair of f32/f64 globals (re, im) keeping
// the name shape (fc_re/fc_im etc., long double collapses to f64), and
// func's VLA parameter m[n] and local array[n] become a fixed [4]i32
// array plus an n parameter that bounds the element reads (the accesses
// stay in bounds for the n=2 call). main is added (C has none) and checks
// func's descriptor result. ptr is avoided throughout (local/global ptr
// and null to a ptr param do not lower; use integers/arrays).
var fc_re: f32 = 0.0;
var fc_im: f32 = 0.0;
var dc_re: f64 = 0.0;
var dc_im: f64 = 0.0;
var ldc_re: f64 = 0.0;
var ldc_im: f64 = 0.0;

fn func(n: i32, m: [4]i32) -> i32 {
    var array: [4]i32 = [0, 0, 0, 0];
    var i: i32 = 0;
    while (i < n) {
        array[i] = m[i];
        i += 1;
    }
    var total: i32 = 0;
    var j: i32 = 0;
    while (j < n) {
        total += array[j];
        j += 1;
    }
    return total;
}

fn main() -> i32 {
    var m: [4]i32 = [3, 4, 0, 0];
    if (func(2, m) != 7) { return 1; }
    var fcr: f32 = 0.0;
    unsafe { fcr = fc_re; }
    if (fcr != 0.0) { return 1; }
    return 0;
}
