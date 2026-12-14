// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-nodiscard.c
// tags: sema c2x
// review: ok
// c-note: upstream is -verify: the nodiscard warnings (ignoring returns of
// S4/S3/get_i/E2-valued fn, expression results One/(enum E2)(0)/
// (struct S4){1}, enable_missile_safety_mode, the #define M case, and
// get_wurint), the expected-warning on the [[nodiscard]] int i global
// and the [[nodiscard]] typedef NoDInt (attribute ignored), and the
// __has_c_attribute(nodiscard) static assert. SafeC has no [[]]
// attributes, so every list is dropped and each declaration kept well
// formed: S1/S2 structs, S3 (the "Wrong"-argument error case becomes the
// plain struct) with get_s3, f1, E1 (One), the misplaced-attribute
// global i becomes a plain i32 global, S4 with get_s, E2 (Two) with
// get_e, get_i, error_info with enable_missile_safety_mode and
// launch_missiles, f3 (for the #define M case, kept as a plain c_uint
// helper since 0 as c_uint is E314), and the typedefs NoDInt/WUInt/
// WURInt with their getters. Enum-typed fields/returns fail the emitter,
// so get_e returns i32 (probe-verified: an enum-returning fn also
// fails, so the enum value becomes an i32 0); struct returns lower.
// f2/f4 keep the ignored-return shapes as assigned-and-read locals
// (assigning the struct/enum values into locals and summing a field /
// the int), which is the well-formed form of the warning cases; the
// (void) casts drop. GH104391 becomes gh104391. main is added (C test
// has none) and checks the kept shapes.
struct S1 {
    i: i32
}

struct S2 {
    i: i32
}

struct S3 {
    i: i32
}

fn get_s3() -> S3 {
    return S3 { i: 3 };
}

fn f1() -> i32 {
    return 1;
}

enum E1 {
    One
}

var i_glob: i32 = 0;

struct S4 {
    i: i32
}

fn get_s() -> S4 {
    return S4 { i: 4 };
}

enum E2 {
    Two
}

fn get_e() -> i32 {
    return 0;
}

fn get_i() -> i32 {
    return 5;
}

struct error_info {
    i: i32
}

fn enable_missile_safety_mode() -> error_info {
    return error_info { i: 6 };
}

fn launch_missiles() -> void {
}

type NoDInt = i32;

type WUInt = i32;

type WURInt = i32;

fn get_nodint() -> NoDInt {
    return 7;
}

fn get_wuint() -> WUInt {
    return 8;
}

fn get_wurint() -> WURInt {
    return 9;
}

fn f3() -> c_uint {
    var seven: c_uint = 7;
    return seven;
}

fn gh104391() -> i32 {
    var m: c_uint = f3() as c_uint;
    return m as i32;
}

fn f2() -> i32 {
    var sv: S4 = get_s();
    var tv: S3 = get_s3();
    var iv: i32 = get_i();
    var ev: i32 = get_e();
    var one_v: i32 = (E1.One as i32);
    var e2v: i32 = 0;
    var s4v: S4 = S4 { i: 4 };
    return sv.i + tv.i + iv + ev + one_v + e2v + s4v.i;
}

fn test_missiles() -> i32 {
    var ev: error_info = enable_missile_safety_mode();
    launch_missiles();
    return ev.i;
}

fn f4() -> i32 {
    var a: i32 = get_nodint();
    var b: i32 = get_wuint();
    var c: i32 = get_wurint();
    return a + b + c;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var s1v: S1 = S1 { i: 1 };
    var s2v: S2 = S2 { i: 2 };
    if (s1v.i + s2v.i != 3) { bad += 1; }
    if (f1() != 1) { bad += 1; }
    if ((E1.One as i32) != 0) { bad += 1; }
    if ((E2.Two as i32) != 0) { bad += 1; }
    if (f2() != 16) { bad += 1; }
    if (test_missiles() != 6) { bad += 1; }
    if (gh104391() != 7) { bad += 1; }
    if (f4() != 24) { bad += 1; }
    return bad;
}
