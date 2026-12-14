// source: refs/rust/src/llvm-project/clang/test/Sema/callingconv-iamcu.c
// tags: sema
// review: ok
// c-note: upstream (-verify, -triple i686-intel-elfiamcu) expects warnings
// that fastcall/stdcall/thiscall/pcs/intel_ocl_bicc conventions are
// unsupported on this target, errors for attribute arguments
// (fastcall(1), cdecl(1), pcs with wrong arity/kind), and a warning that
// stdcall on a struct applies only to functions. SafeC has no calling-
// convention or pcs attributes, so every qualifier is dropped and each
// well-formed shape keeps one plain definition; the arity/kind-error
// declarations (baz, ctest1, pcs1-pcs4, pcs7) keep their names as plain
// definitions returning 0 so the ok_ file stays well formed. `float *`
// parameters become i32 (ptr parameters do not lower), `...` variadic
// tails are dropped, and empty struct type_test gets an i32 field
// (empty structs fail). Main added for run mode (no C main).
type Handler = (i32) -> void;
type PROC = () -> void;

struct type_test {
    x: i32
}

fn foo(a: i32) -> void {
}

fn bar(a: i32) -> void {
}

fn baz(a: i32) -> void {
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

fn ctest3() -> void {
}

fn ctest4(x: i32) -> void {
}

fn inteloclbifunc(a: i32) -> void {
}

fn main() -> i32 {
    foo(0);
    bar(0);
    baz(0);
    test2(0);
    test3(0);
    test4(0);
    ctest0();
    ctest1(0.0);
    ctest2();
    ctest3();
    ctest4(0);
    inteloclbifunc(0);
    var t: type_test = type_test { x: 0 };
    if (t.x != 0) {
        return 1;
    }
    return 0;
}
