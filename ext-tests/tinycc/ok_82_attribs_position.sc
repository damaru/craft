// source: refs/tinycc/tests/tests2/82_attribs_position.c
// tags: portable c89 needs-libc gcc-ext
// run: 42
// run: 42
// c-note: __attribute__((packed/stdcall/noinline/unused)) dropped:
// c-note: SafeC fn-pointer calls are stack-balanced by construction
// c-note: and layout is not observed (only through-call results).
// c-note: Parameters named foo/bar/baz renamed x1/x2/x3 (foo would
// c-note: shadow the foo function). Casts of function_pointer to
// c-note: typed fn pointers become typed fn-pointer variables.
use io = cinclude("stdio.h");

type u16x = c_ushort;
type u8x = c_uchar;
union Unaligned16a { u: u16x, b: [2]u8x }
union Unaligned16b { u: u16x, b: [2]u8x }
fn foo() -> void {
}
fn some_stdcall_func(x1: i32, x2: i32, x3: i32) -> i32 {
    return 43;
}
fn actual_function() -> i32 {
    return 42;
}
fn label_attribute() -> i32 {
    return 0;
}
var globalvar_g: i32 = 0;
fn main() -> i32 {
    var fp0: () -> i32 = actual_function;
    var a: i32 = fp0();
    io.printf("%i\n", a);
    var fp1: () -> i32 = actual_function;
    var b: i32 = fp1();
    io.printf("%i\n", b);
    var sc: (i32, i32, i32) -> i32 = some_stdcall_func;
    var r0: i32 = sc(1, 10, 100);
    var r1: i32 = some_stdcall_func(2, 20, 200);
    var sc2: (i32, i32, i32) -> i32 = some_stdcall_func;
    var r2: i32 = sc2(3, 30, 300);
    var localvar: i32 = 42;
    var i: i32 = 0;
    for (i = 0; i < 1024; i += 1) {
        unsafe { globalvar_g = i; }
        var rr: i32 = sc(4, 40, 400);
        var gv: i32 = 0;
        unsafe { gv = globalvar_g; }
        if (localvar != 42 || gv != i) {
            io.printf("error, localvar=%d i=%d globalvar=%d\n", localvar, i, gv);
        }
    }
    return 0;
}
