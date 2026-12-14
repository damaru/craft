// source: refs/rust/src/llvm-project/clang/test/C/C99/n809_3.c
// tags: conformance c99
// review: fixed f_global and d_local accesses wrapped in unsafe (ISS-173)
// c-note: upstream is -emit-llvm FileCheck that static _Complex float
// f_global and static _Complex double d_local in func are zero-initialised
// {float,float}/{double,double}. SafeC has no complex types or static
// locals, so CF/CD lane structs are used: f_global is a file-scope var
// (zero initialised lanes, like f32 0.0) and d_local is a file-scope var
// standing in for the function-static (same zero-init shape; assignment
// d_local = f_global becomes lane copies via cf_to_cd). Const struct
// literals avoided by var globals. main added (upstream none), checks
// zero lanes then assignment carries re/im.
// c-note: the item-level var globals are read/written inside statement-form unsafe (ISS-173).
struct CF { re: f32, im: f32 }
struct CD { re: f64, im: f64 }
var f_global: CF = CF { re: 0.0, im: 0.0 };
var d_local: CD = CD { re: 0.0, im: 0.0 };
fn func() -> i32 {
    unsafe {
        d_local = CD { re: f_global.re as f64, im: f_global.im as f64 };
    }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    unsafe {
        if (f_global.re != 0.0) { bad += 1; }
        if (f_global.im != 0.0) { bad += 1; }
        if (d_local.re != 0.0) { bad += 1; }
        if (d_local.im != 0.0) { bad += 1; }
        f_global = CF { re: 3.0, im: 4.0 };
    }
    if (func() != 0) { bad += 1; }
    unsafe {
        if (d_local.re != 3.0) { bad += 1; }
        if (d_local.im != 4.0) { bad += 1; }
    }
    return bad;
}
