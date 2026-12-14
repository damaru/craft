// source: refs/rust/src/llvm-project/clang/test/Sema/empty1.c
// tags: sema
// review: ok
// c-note: upstream warns every empty / zero-size struct or union has size 0 in
// C but 1 in C++, and that pointer subtraction on pointers to zero-size (or
// incomplete, or zero-length-array) types is UB / an error. SafeC has a
// C++-like layout and empty structs fail to build (empty struct emits a
// sizeless C struct), so every empty type gets one dummy i32 field standing
// for the C++ size-1 placeholder; bit-field-only forms (int : 0) become that
// same dummy field (bit-fields have no SafeC form). Pointer parameters of the
// funcs become i32 descriptors (local/global ptr, most derefs and null to a
// ptr param do not lower; use integers), so pointer subtraction becomes
// integer subtraction of the descriptors, which is 0 for equal operands --
// well-formed shape kept, the UB warnings have no SafeC counterpart. The
// incomplete-struct and incomplete-array funcs (func_7, func_9) keep the
// i32-descriptor shape without the incomplete type. Arrays of the empty
// structs become [1]i32 descriptor locals. Function-pointer-to-array params
// become i32 descriptors too. Added main returning 0 (upstream is
// -fsyntax-only, no main); it calls each func with equal descriptors.
struct emp_1 { dummy: i32 }
union emp_2 { dummy: i32 }
struct emp_3 { dummy: i32 }
union emp_4 { dummy: i32 }
struct emp_5 { dummy: i32 }
union emp_6 { dummy: i32 }
struct emp_7 { f1: emp_1 }
union emp_8 { f1: emp_1 }
struct emp_9 { f1: emp_1, f2: emp_2 }

fn func_1p(x: i32) -> i32 { return x - 5; }
fn func_1() -> i32 {
    var v: [1]i32 = [0];
    return v[0] - v[0];
}
fn func_2(x: i32) -> i32 { return 1 + x - x; }
fn func_3(x: i32, y: i32) -> i32 { return x - y; }
fn func_4(x: i32, y: i32) -> i32 { return x - y; }
fn func_5(x: i32, y: i32) -> i32 { return x - y; }
fn func_6() -> i32 {
    var v: [1]i32 = [0];
    return v[0] - v[0];
}
fn func_7(x: i32, y: i32) -> i32 { return x - y; }
fn func_8(x: i32, y: i32) -> i32 { return x - y; }
fn func_9(x: i32, y: i32) -> i32 { return x - y; }
fn func_10(x: i32, y: i32) -> i32 { return x - y; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (func_1p(5) != 0) { bad += 1; }
    if (func_1() != 0) { bad += 1; }
    if (func_2(3) != 1) { bad += 1; }
    if (func_3(4, 4) != 0) { bad += 1; }
    if (func_4(4, 4) != 0) { bad += 1; }
    if (func_5(4, 4) != 0) { bad += 1; }
    if (func_6() != 0) { bad += 1; }
    if (func_7(2, 2) != 0) { bad += 1; }
    if (func_8(2, 2) != 0) { bad += 1; }
    if (func_9(2, 2) != 0) { bad += 1; }
    if (func_10(2, 2) != 0) { bad += 1; }
    return bad;
}
