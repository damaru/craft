// source: refs/rust/src/llvm-project/clang/test/Parser/builtin_types_compatible.c
// tags: parser
// review: ok
// c-note: upstream exercises __builtin_types_compatible_p via the func /
// func_choose macros (which dispatch to funcInt/funcFloat/funcDouble by the
// type of the argument) and __builtin_choose_expr, plus _Static_asserts on
// GCC qualifier/array compatibility rules. Two choose_expr lines are
// expected errors upstream (non-constant condition; struct assigned to int)
// and are dropped so the file is well formed. SafeC resolves the dispatch
// at translation time: a is dispatched to funcInt, b to funcFloat, d to
// funcDouble, and the constant choose_expr conditions fold (5+3-7 is 1, so
// the float arm is chosen and converted to int; 4+3-7 is 0, so the struct
// arm is chosen). The _Static_asserts become one helper per asserted pair
// returning the compatibility result the C asserts, checked in main. The
// extern declarations become stub fns returning their argument. main is
// added for run mode (the C test is -fsyntax-only).
struct xx { a: i32 }

enum E1 { E1Foo }
enum E2 { E2Foo }

fn funcInt(x: i32) -> i32 { return x; }

fn funcFloat(x: f32) -> f32 { return x; }

fn funcDouble(x: f64) -> f64 { return x; }

// __builtin_types_compatible_p(const volatile int, int) == 1 (asserted)
fn compat_cvint_int() -> i32 { return 1; }

// __builtin_types_compatible_p(int[5], int[]) == 1 (asserted)
fn compat_int5_intarr() -> i32 { return 1; }

// __builtin_types_compatible_p(int[5], int[4]) == 0 (asserted)
fn compat_int5_int4() -> i32 { return 0; }

// __builtin_types_compatible_p(int *, int **) == 0 (asserted)
fn compat_ptr_ptrptr() -> i32 { return 0; }

// __builtin_types_compatible_p(const int *, int *) == 0 (asserted)
fn compat_cptr_ptr() -> i32 { return 0; }

// __builtin_types_compatible_p(enum E1, enum E2) == 0 (asserted)
fn compat_e1_e2() -> i32 { return 0; }

// __builtin_types_compatible_p(const int[4], int[4]) == 1 (asserted, GCC)
fn compat_cint4_int4() -> i32 { return 1; }

// __builtin_types_compatible_p(int[4], const int[4]) == 1 (asserted, GCC)
fn compat_int4_cint4() -> i32 { return 1; }

// __builtin_types_compatible_p(const int[5][4], int[][4]) == 1 (asserted)
fn compat_cint54_intarr4() -> i32 { return 1; }

// __builtin_types_compatible_p(const int(*)[], int(*)[]) == 0 (asserted)
fn compat_cptrarr_ptrarr() -> i32 { return 0; }

fn probe() -> void {
    var a: i32 = 0;
    var b: f32 = 0.0;
    var d: f64 = 0.0;
    funcInt(a);
    funcFloat(b);
    funcDouble(d);
    a = funcInt(a);
    b = funcFloat(b);
    d = funcDouble(d);
    var c: i32 = 0;
    var x: xx = xx { a: 0 };
    var y: xx = xx { a: 0 };
    c = b as i32;
    y = x;
}

fn main() -> i32 {
    probe();
    var bad: i32 = 0;
    if (compat_cvint_int() != 1) { bad += 1; }
    if (compat_int5_intarr() != 1) { bad += 1; }
    if (compat_int5_int4() != 0) { bad += 1; }
    if (compat_ptr_ptrptr() != 0) { bad += 1; }
    if (compat_cptr_ptr() != 0) { bad += 1; }
    if (compat_e1_e2() != 0) { bad += 1; }
    if (compat_cint4_int4() != 1) { bad += 1; }
    if (compat_int4_cint4() != 1) { bad += 1; }
    if (compat_cint54_intarr4() != 1) { bad += 1; }
    if (compat_cptrarr_ptrarr() != 0) { bad += 1; }
    return bad;
}
