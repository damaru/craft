// source: refs/rust/src/llvm-project/clang/test/Sema/unnamed-bitfield-init.c
// tags: sema
// review: fixed E401: reads of the aggregate global `sa` wrapped in a statement-form `unsafe { }` (item-level const struct literal is ISS-181)
// c-note: upstream is a 7-line -verify expected-no-diagnostics file: typedef struct {int a; int:24; char b;} S; S a={1,2}; SafeC has no bit-fields and no unnamed fields: anonymous field omitted, plain fields a:i32 b:i32 (char as i32 to avoid x as c_char undefined helper) with widths dropped, global var named sa because a as global name collides check later, init S{1,2-positional-as-named} keeps shape. Added main (C has none) returning 0 after field checks.
struct S { a: i32, b: i32 }
var sa: S = S { a: 1, b: 2 };
fn main() -> i32 {
    var bad: i32 = 0;
    unsafe {
        if (sa.a != 1) { bad += 1; }
        if (sa.b != 2) { bad += 1; }
    }
    return bad;
}
