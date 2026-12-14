// source: refs/rust/src/llvm-project/clang/test/Sema/callingconv.c
// tags: sema
// review: ok
// c-note: upstream (-verify, i386, also -fms-compatibility) expects
// errors for fastcall(1)/cdecl(1) arguments, variadic thiscall, pcs
// arity/kind, and incompatible function-pointer types; warnings for
// unsupported conventions (pcs on i386, aarch64/amdgpu/sycl/device
// kernels, vectorcall on a builtin) and stdcall on a struct. SafeC has
// no calling-convention/pcs attributes, so every qualifier is dropped
// and each name keeps one plain definition; error-marked declarations
// (baz, ctest1, test4, pcs1-pcs7, aavpcs, aasvepcs, amdgpu_kernel,
// device_kernel, sycl_kernel, inteloclbifunc) keep their shape as
// plain definitions. `float *` params become i32 (ptr params do not
// lower), `...` tails are dropped, empty struct type_test gets an i32
// field, and the typedef_fun variable/definition clash folds to the
// function only. Main added for run mode (no C main).
type Handler = (i32) -> void;
type PROC = () -> void;
type typedef_fun_t = (i32) -> void;

struct type_test {
    x: i32
}

fn foo(a: i32) -> void {
}

fn bar(a: i32) -> void {
}

fn baz(a: i32) -> void {
}

fn test0() -> void {
}

fn test1() -> void {
}

fn test2(a: i32) -> void {
}

fn test3(a: i32) -> void {
}

fn test4(a: i32) -> void {
}

fn ctest0() -> void {
}

fn ctest1(x: f32) -> void {
}

var pfoo: (i32) -> void = foo;
var pbar: (i32) -> void = bar;
var ptest1: () -> void = test1;
var pctest0: () -> void = ctest0;

fn ctest2() -> void {
}

var pctest2: () -> void = ctest2;
var H: Handler = foo;

fn pcs1() -> i32 {
    return 0;
}

fn pcs2() -> i32 {
    return 0;
}

fn pcs3() -> i32 {
    return 0;
}

fn pcs4() -> i32 {
    return 0;
}

fn pcs5() -> i32 {
    return 0;
}

fn pcs6() -> i32 {
    return 0;
}

fn pcs7() -> i32 {
    return 0;
}

fn aavpcs() -> i32 {
    return 0;
}

fn aasvepcs() -> i32 {
    return 0;
}

fn amdgpu_kernel() -> i32 {
    return 0;
}

fn device_kernel() -> i32 {
    return 0;
}

fn sycl_kernel() -> i32 {
    return 0;
}

fn ctest3() -> void {
}

fn ctest4(x: i32) -> void {
}

fn inteloclbifunc(a: i32) -> void {
}

fn typedef_fun(x: i32) -> void {
}

fn builtin_unreachable() -> void {
}

fn main() -> i32 {
    foo(0);
    bar(0);
    baz(0);
    test0();
    test1();
    test2(0);
    test3(0);
    test4(0);
    ctest0();
    ctest1(0.0);
    ctest2();
    ctest3();
    ctest4(0);
    inteloclbifunc(0);
    typedef_fun(0);
    builtin_unreachable();
    var t: type_test = type_test { x: 0 };
    if (t.x != 0) {
        return 1;
    }
    return 0;
}
