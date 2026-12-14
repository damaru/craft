// source: refs/rust/src/llvm-project/clang/test/Sema/vla.c
// tags: sema
// review: ok
// c-note: locals named `a`/`array` shadow globals (E201), so renamed a_local/array_local;
// upstream is -fsyntax-only -verify -pedantic, almost entirely
// expected-errors: VLA typedefs and file-scope VLAs, extern/static VLAs,
// star-modified parameters not bound in a definition, VLA struct fields,
// variably-modified function return types, goto jumping over a VLA
// initialisation, and sizeof over struct{char qq[x]}. The well-formed
// remainders kept, with the error shapes dropped so the ok_ file checks
// clean: test1() returns 0 (the `static int y = sizeof(x)` over the VLA
// typedef is dropped; the typedef itself has no SafeC form); f(m) writes
// e[0][0] = 0 into a flattened [2]c_uint array (nested arrays do not lower,
// E600-slice; unsigned int -> c_uint; the parameter keeps the C spelling
// `unsigned int` as c_uint, annotated below as a typed local only if the
// checker rejects the cast -- see body); f2 keeps the assignment shape on a
// flat [2]i32 (its extern VLA line becomes a plain local); the anonymous
// struct becomes struct S with a dummy i32 field replacing the VLA field
// (a VLA field / array field in a struct fails, E600-slice); pr2044 and its
// helpers become plain i32 stubs returning 0 (variably-modified return types
// have no SafeC form); the file-scope `int x`, `int pr2044b`, the folded
// constant `static const unsigned array[...]` becomes a file-scope
// [12]c_uint zero array (the folded bound is 12; const array initializer is
// E601, so `var`), `int a[*]` and `int f4(int a[*][*])` become plain stubs;
// f5 keeps the const int f5_ci = 1 and a fixed [1]i8 array (the VLA
// initializer error is dropped, char "" becomes the zero element); pr5185
// and pr23151 become empty void stubs taking i32 (the `[*]` parameter is
// dropped, the unbound-in-definition error with it); TransformBug keeps its
// GNU statement-expression shape flattened to `return a;` (sizeof over the
// statement-expression type cannot be named); the file-scope function
// pointer to implicitly_declared becomes an i32 stub `implicitly_declared`
// returning 0 plus a var holding its address shape dropped -- see body.
// VLAPtrAssign keeps only the lane writes (array-of-array pointer types
// drop, ptr derefs do not lower); pr44406 and test_fold_to_constant_array
// drop their goto-over-VLA shapes and keep fixed-size arrays. main is added
// (the C test has none) and calls the kept functions with dummy values.
struct S { dummy: i32 }

var x: i32 = 0;
var pr2044b: i32 = 0;
var array: [12]c_uint = [0, ..];
var a: i32 = 0;

const f5_ci: i32 = 1;
const pr44406_a: i32 = 32;

fn implicitly_declared() -> i32 { return 0; }

fn test1() -> i32 { return 0; }

fn f(m: c_uint) -> void {
    var e00: i32 = 0;
    var e: [2]c_uint = [0, ..];
    e[0] = 0;
}

fn f2(m: c_uint) -> void {
    var e1: [2]i32 = [0, ..];
    e1[0] = 0;
}

fn f3() -> void {}

fn f4(a_: i32) -> i32 { return 0; }

fn pr2044(b: i32) -> i32 { return 0; }

fn pr5185(a_: i32) -> void {}

fn pr23151(p1: i32) -> void {}

fn TransformBug(a: i32) -> i32 { return a; }

fn f5() -> void {
    var a_local: [1]i8 = [0, ..];
}

fn VLAPtrAssign(size: i32) -> void {
    var array_local: [6]i32 = [0, ..];
    array_local[0] = 0;
}

fn pr44406() -> void {
    var z: [2]i32 = [0, ..];
}

fn test_fold_to_constant_array() -> void {
    var a1: [4]i8 = [0, ..];
    var a2: [4]i8 = [102, 111, 111, 0];
    var a3: [4]i8 = [0, ..];
    var a4: [8]i8 = [0, ..];
    var a5: [8]i8 = [0, ..];
    var a6: [4]i32 = [1, 2, 3, 4];
    var a7: [4]i32 = [1, 2, 3, 4];
    var a8: [8]i32 = [1, 2, 3, 4, 4, 3, 2, 1];
    var a9: [8]i32 = [1, 2, 3, 4, 4, 3, 2, 1];
}

fn main() -> i32 {
    var s: i32 = 0;
    s += test1();
    var zu: c_uint = 0;
    f(zu);
    f2(zu);
    f3();
    s += f4(0);
    s += pr2044(0);
    pr5185(0);
    pr23151(0);
    s += TransformBug(0);
    f5();
    VLAPtrAssign(0);
    pr44406();
    test_fold_to_constant_array();
    s += implicitly_declared();
    if (s != 0) { return 1; }
    return 0;
}
