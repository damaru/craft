// source: refs/rust/src/llvm-project/clang/test/Sema/bitfield-promote.c
// tags: sema
// review: fixed y is i32 (the C file's final `int y;`); build blocked by ISS-177
// c-note: expected-no-diagnostics upstream. The C test redeclares variables
// with __typeof__ of bit-field expressions to check their promoted types.
// SafeC has no bit-fields (the members are plain) and no __typeof__, so each
// check is ordinary arithmetic on the member with the promoted type written
// explicitly (the final `int y;` makes y an i32; both __typeof__ spellings
// promote to int), and main verifies the resulting values. The build of this
// test is blocked by the compiler defect ISS-177 (a struct field of enum type
// is laid out as 2 bytes), so the emitted layout check for struct S fails.
enum E { ec1, ec2, ec3 }

struct X { x: c_uint }
struct X1 { x: i32 }
struct S {
    e: E,
    us: c_ushort,
    ul1: c_ulonglong,
    ul2: c_ulonglong,
}

fn main() -> i32 {
    // struct {unsigned x : 2;} x; __typeof__((x.x+=1)+1) y;
    // __typeof__(x.x<<1) y; int y;  -- the last declaration wins, so y is int
    var x: X = X { x: 0 };
    x.x = x.x + 1;
    var y: i32 = (x.x as i32) + 1;

    // struct { int x : 8; } x1; __typeof__(((long long)x1.x + 1)) y1;
    var x1: X1 = X1 { x: 0 };
    var y1: c_longlong = (x1.x as c_longlong) + 1;

    var s: S = S { e: E.ec1, us: 0, ul1: 0, ul2: 0 };
    // __typeof(s.e + s.e) x_e; is int
    var x_e: i32 = s.e as i32 + s.e as i32;
    // __typeof(s.us + s.us) x_us; is int
    var x_us: i32 = s.us as i32 + s.us as i32;
    // __typeof(s.ul1 + s.ul1) x_ul1; is int
    var x_ul1: i32 = s.ul1 as i32 + s.ul1 as i32;
    // __typeof(s.ul2 + s.ul2) x_ul2; is unsigned long long
    var x_ul2: c_ulonglong = s.ul2 + s.ul2;

    if (y != 2 || y1 != 2 || x_e != 0 || x_us != 0 || x_ul1 != 0 || x_ul2 != 0) {
        return 1;
    }
    return 0;
}
